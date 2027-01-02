#include "shared_gunpacks.h"

#include <base/hash.h>
#include <base/log.h>
#include <base/str.h>
#include <base/io.h>
#include <base/time.h>
#include <engine/client.h>
#include <engine/gfx/image_loader.h>
#include <engine/graphics.h>
#include <engine/http.h>
#include <engine/shared/config.h>
#include <engine/shared/json.h>
#include <engine/storage.h>
#include <game/client/gameclient.h>
#include <generated/client_data.h>

#include <algorithm>
#include <filesystem>
#include <cstdlib>
#include <optional>
#include <vector>

namespace
{
	struct SDirEntry
	{
		std::string m_Name;
		uint64_t m_Size = 0;
		time_t m_Modified = 0;
	};

	int CollectCacheFiles(const char *pName, int IsDir, int StorageType, void *pUser)
	{
		if(IsDir)
			return 0;
		if(!str_endswith_nocase(pName, ".png"))
			return 0;
		auto *pvFiles = static_cast<std::vector<SDirEntry> *>(pUser);
		SDirEntry Entry;
		Entry.m_Name = pName;
		pvFiles->push_back(std::move(Entry));
		return 0;
	} // src_do

	std::string EscapeJsonString(const char *pInput)
	{
		std::string Out;
		if(!pInput)
			return Out;
		for(const unsigned char *p = reinterpret_cast<const unsigned char *>(pInput); *p; ++p)
		{
			switch(*p)
			{
			case '"': Out += "\\\""; break;
			case '\\': Out += "\\\\"; break;
			case '\b': Out += "\\b"; break;
			case '\f': Out += "\\f"; break;
			case '\n': Out += "\\n"; break;
			case '\r': Out += "\\r"; break;
			case '\t': Out += "\\t"; break;
			default:
				if(*p < 0x20)
				{
					char aHex[8];
					str_format(aHex, sizeof(aHex), "\\u%04x", static_cast<unsigned int>(*p));
					Out += aHex;
				}
				else
				{
					Out += static_cast<char>(*p);
				}
				break;
			}
		}
		return Out;
	} // src_do
}

void CSharedGunpacks::OnInit()
{
	Storage()->CreateFolder(CACHE_DIR, IStorage::TYPE_SAVE);
	m_aKinds[static_cast<int>(EAssetKind::GAME)].m_Kind = EAssetKind::GAME;
	m_aKinds[static_cast<int>(EAssetKind::EMOTICONS)].m_Kind = EAssetKind::EMOTICONS;
	m_aKinds[static_cast<int>(EAssetKind::PARTICLES)].m_Kind = EAssetKind::PARTICLES;
	LoadUploadedHashes(); // src_do
	StartWorker();
} // src_do

void CSharedGunpacks::OnShutdown()
{
	AbortAllRequests();
	StopWorker();
	UnloadAllPacks();
} // src_do

void CSharedGunpacks::OnReset()
{
	AbortAllRequests();
	for(auto &State : m_aKinds)
	{
		State.m_PlayerHashes.clear();
		State.m_LastLoadedPlayerHashes.clear(); // src_do
		State.m_LastLocalName.clear();
		State.m_LastDummyName.clear(); // src_do
		State.m_PendingDummyName.clear(); // src_do
		State.m_PendingDummyHash.clear(); // src_do
		State.m_NextHeartbeatTime = 0;
		State.m_NextPollTime = 0;
		State.m_NextLocalCheckTime = 0;
		State.m_NextUploadRetryTime = 0;
		State.m_NeedsHeartbeatSync = false; // src_do
	}
	m_SeenClientRevisions.clear(); // src_do
	m_NextInfoRetryTime = 0; // src_do
	m_InfoRetriesLeft = 0; // src_do
	m_LastServerAddr.clear();
	m_LastError.clear();
} // src_do

bool CSharedGunpacks::IsKindEnabled(EAssetKind Kind) const
{
	switch(Kind)
	{
	case EAssetKind::GAME: return true;
	case EAssetKind::EMOTICONS: return g_Config.m_EcSharedGunpacksEmoticons != 0;
	case EAssetKind::PARTICLES: return g_Config.m_EcSharedGunpacksParticles != 0;
	default: return false;
	}
} // src_do

const char *CSharedGunpacks::KindAssetConfig(EAssetKind Kind) const
{
	switch(Kind)
	{
	case EAssetKind::GAME: return g_Config.m_ClAssetGame;
	case EAssetKind::EMOTICONS: return g_Config.m_ClAssetEmoticons;
	case EAssetKind::PARTICLES: return g_Config.m_ClAssetParticles;
	default: return "default";
	}
} // src_do

const char *CSharedGunpacks::KindDirectory(EAssetKind Kind) const
{
	switch(Kind)
	{
	case EAssetKind::GAME: return "game";
	case EAssetKind::EMOTICONS: return "emoticons";
	case EAssetKind::PARTICLES: return "particles";
	default: return "game";
	}
} // src_do

const char *CSharedGunpacks::KindFilename(EAssetKind Kind) const
{
	switch(Kind)
	{
	case EAssetKind::GAME: return "game.png";
	case EAssetKind::EMOTICONS: return "emoticons.png";
	case EAssetKind::PARTICLES: return "particles.png";
	default: return "game.png";
	}
} // src_do

std::string CSharedGunpacks::KindServerKey(EAssetKind Kind, const std::string &ServerAddr) const
{
	switch(Kind)
	{
	case EAssetKind::GAME: return ServerAddr;
	case EAssetKind::EMOTICONS: return ServerAddr + "|emoticons";
	case EAssetKind::PARTICLES: return ServerAddr + "|particles";
	default: return ServerAddr;
	}
} // src_do

std::string CSharedGunpacks::PackCacheKey(EAssetKind Kind, const std::string &Hash) const
{
	return std::to_string(static_cast<int>(Kind)) + ":" + Hash;
} // src_do

bool CSharedGunpacks::IsValidHash(const char *pHash) const
{
	if(!pHash)
		return false;
	const int Len = str_length(pHash);
	if(Len != SHA256_DIGEST_LENGTH * 2)
		return false;
	for(int i = 0; i < Len; ++i)
	{
		const char c = pHash[i];
		const bool IsHex = (c >= '0' && c <= '9') || (c >= 'a' && c <= 'f') || (c >= 'A' && c <= 'F');
		if(!IsHex)
			return false;
	}
	return true;
} // src_do

bool CSharedGunpacks::IsDefaultToken(const char *pHash) const
{
	return pHash && str_comp_nocase(pHash, "default") == 0;
} // src_do

std::string CSharedGunpacks::CurrentServerAddress() const
{
	if(Client()->State() != IClient::STATE_ONLINE)
		return {};
	char aAddr[NETADDR_MAXSTRSIZE];
	net_addr_str(&Client()->ServerAddress(), aAddr, sizeof(aAddr), true);
	return aAddr;
} // src_do

const char *CSharedGunpacks::LocalPlayerName() const
{
	const int MainLocalId = GameClient()->m_aLocalIds[0];
	if(MainLocalId >= 0 && MainLocalId < MAX_CLIENTS)
	{
		const char *pMainName = GameClient()->m_aClients[MainLocalId].m_aName;
		if(pMainName && pMainName[0])
			return pMainName;
	}
	const int LocalId = GameClient()->m_Snap.m_LocalClientId;
	if(LocalId >= 0 && LocalId < MAX_CLIENTS)
	{
		const char *pServerName = GameClient()->m_aClients[LocalId].m_aName;
		if(pServerName && pServerName[0])
			return pServerName;
	}
	return g_Config.m_PlayerName;
} // src_do

const char *CSharedGunpacks::DummyPlayerName() const
{
	if(!Client()->DummyConnected())
		return nullptr;
	const int DummyId = GameClient()->m_aLocalIds[1];
	if(DummyId >= 0 && DummyId < MAX_CLIENTS)
	{
		const char *pDummyName = GameClient()->m_aClients[DummyId].m_aName;
		if(pDummyName && pDummyName[0])
			return pDummyName;
	}
	return nullptr;
} // src_do

const CSharedGunpacks::SPackEntry *CSharedGunpacks::FindPackForClient(int ClientId, EAssetKind Kind) const
{
	if(!g_Config.m_EcSharedGunpacks || !g_Config.m_EcSharedGunpacksOthers || !IsKindEnabled(Kind))
		return nullptr;
	if(ClientId < 0 || ClientId >= MAX_CLIENTS)
		return nullptr;
	if(ClientId == GameClient()->m_Snap.m_LocalClientId || ClientId == GameClient()->m_aLocalIds[0] || ClientId == GameClient()->m_aLocalIds[1])
		return nullptr;

	const char *pName = GameClient()->m_aClients[ClientId].m_aName;
	if(!pName[0])
		return nullptr;

	const SKindState &State = m_aKinds[static_cast<int>(Kind)];
	auto PlayerIt = State.m_PlayerHashes.find(pName);
	if(PlayerIt == State.m_PlayerHashes.end())
		return nullptr;

	if(IsDefaultToken(PlayerIt->second.c_str())) // src_do
	{
		State.m_LastLoadedPlayerHashes.erase(pName);
		return nullptr;
	}

	auto PackIt = m_Packs.find(PackCacheKey(Kind, PlayerIt->second));
	if(PackIt != m_Packs.end() && PackIt->second.m_Loaded)
	{
		State.m_LastLoadedPlayerHashes[pName] = PlayerIt->second; // src_do
		PackIt->second.m_LastUsedTime = time_get(); // src_do
		return &PackIt->second;
	}

	// src_do: while new pack is downloading/decoding, keep showing the previous loaded pack (zero flash)
	auto PrevIt = State.m_LastLoadedPlayerHashes.find(pName);
	if(PrevIt != State.m_LastLoadedPlayerHashes.end())
	{
		auto PrevPackIt = m_Packs.find(PackCacheKey(Kind, PrevIt->second));
		if(PrevPackIt != m_Packs.end() && PrevPackIt->second.m_Loaded)
		{
			PrevPackIt->second.m_LastUsedTime = time_get();
			return &PrevPackIt->second;
		}
	}
	return nullptr;
} // src_do

IGraphics::CTextureHandle CSharedGunpacks::WeaponTexture(int ClientId, int Weapon) const
{
	if(Weapon >= 0 && Weapon < NUM_WEAPONS)
	{
		if(const SPackEntry *pPack = FindPackForClient(ClientId, EAssetKind::GAME))
		{
			if(pPack->m_aSpriteWeapons[Weapon].IsValid())
				return pPack->m_aSpriteWeapons[Weapon];
		}
		return GameClient()->m_GameSkin.m_aSpriteWeapons[Weapon];
	}
	return IGraphics::CTextureHandle();
} // src_do

IGraphics::CTextureHandle CSharedGunpacks::ProjectileTexture(int ClientId, int Weapon) const
{
	if(Weapon >= 0 && Weapon < NUM_WEAPONS)
	{
		if(const SPackEntry *pPack = FindPackForClient(ClientId, EAssetKind::GAME))
		{
			if(pPack->m_aSpriteWeaponProjectiles[Weapon].IsValid())
				return pPack->m_aSpriteWeaponProjectiles[Weapon];
		}
		return GameClient()->m_GameSkin.m_aSpriteWeaponProjectiles[Weapon];
	}
	return IGraphics::CTextureHandle();
} // src_do

IGraphics::CTextureHandle CSharedGunpacks::MuzzleTexture(int ClientId, int Weapon, int Index) const
{
	if(Weapon >= 0 && Weapon < NUM_WEAPONS && Index >= 0 && Index < 3)
	{
		if(const SPackEntry *pPack = FindPackForClient(ClientId, EAssetKind::GAME))
		{
			if(pPack->m_aaSpriteWeaponsMuzzles[Weapon][Index].IsValid())
				return pPack->m_aaSpriteWeaponsMuzzles[Weapon][Index];
		}
		return GameClient()->m_GameSkin.m_aaSpriteWeaponsMuzzles[Weapon][Index];
	}
	return IGraphics::CTextureHandle();
} // src_do

IGraphics::CTextureHandle CSharedGunpacks::HookHeadTexture(int ClientId) const
{
	if(g_Config.m_EcSharedGunpacksHook)
	{
		if(const SPackEntry *pPack = FindPackForClient(ClientId, EAssetKind::GAME))
		{
			if(pPack->m_SpriteHookHead.IsValid())
				return pPack->m_SpriteHookHead;
		}
	}
	return GameClient()->m_GameSkin.m_SpriteHookHead;
} // src_do

IGraphics::CTextureHandle CSharedGunpacks::HookChainTexture(int ClientId) const
{
	if(g_Config.m_EcSharedGunpacksHook)
	{
		if(const SPackEntry *pPack = FindPackForClient(ClientId, EAssetKind::GAME))
		{
			if(pPack->m_SpriteHookChain.IsValid())
				return pPack->m_SpriteHookChain;
		}
	}
	return GameClient()->m_GameSkin.m_SpriteHookChain;
} // src_do

IGraphics::CTextureHandle CSharedGunpacks::EmoticonTexture(int ClientId, int EmoticonIndex) const
{
	if(EmoticonIndex >= 0 && EmoticonIndex < 16)
	{
		if(const SPackEntry *pPack = FindPackForClient(ClientId, EAssetKind::EMOTICONS))
		{
			if(pPack->m_aSpriteEmoticons[EmoticonIndex].IsValid())
				return pPack->m_aSpriteEmoticons[EmoticonIndex];
		}
		return GameClient()->m_EmoticonsSkin.m_aSpriteEmoticons[EmoticonIndex];
	}
	return IGraphics::CTextureHandle();
} // src_do

IGraphics::CTextureHandle CSharedGunpacks::ParticleTexture(int ClientId, int ParticleIndex) const
{
	if(ParticleIndex >= 0 && ParticleIndex < 10)
	{
		if(const SPackEntry *pPack = FindPackForClient(ClientId, EAssetKind::PARTICLES))
		{
			if(pPack->m_aSpriteParticles[ParticleIndex].IsValid())
				return pPack->m_aSpriteParticles[ParticleIndex];
		}
		return GameClient()->m_ParticlesSkin.m_aSpriteParticles[ParticleIndex];
	}
	return IGraphics::CTextureHandle();
} // src_do

void CSharedGunpacks::ForceSync()
{
	m_LastError.clear();
	for(auto &State : m_aKinds)
	{
		State.m_NextLocalCheckTime = 0;
		State.m_NextUploadRetryTime = 0;
		State.m_NextHeartbeatTime = 0;
		State.m_NextPollTime = 0;
	}
	for(auto It = m_Packs.begin(); It != m_Packs.end();)
	{
		if(It->second.m_Failed)
			It = m_Packs.erase(It);
		else
			++It;
	}
} // src_do

void CSharedGunpacks::ClearCache()
{
	AbortAllRequests();
	UnloadAllPacks();
	m_UploadedHashes.clear();
	m_LastError.clear();
	for(auto &State : m_aKinds)
	{
		State.m_NextLocalCheckTime = 0;
		State.m_NextUploadRetryTime = 0;
		State.m_NextHeartbeatTime = 0;
		State.m_NextPollTime = 0;
		State.m_NeedsHeartbeatSync = false; // src_do
	}
	char aUploadedPath[IO_MAX_PATH_LENGTH]; // src_do
	str_format(aUploadedPath, sizeof(aUploadedPath), "%s/%s", CACHE_DIR, UPLOADED_LIST_FILE);
	Storage()->RemoveFile(aUploadedPath, IStorage::TYPE_SAVE);

	std::vector<SDirEntry> vFiles;
	Storage()->ListDirectory(IStorage::TYPE_SAVE, CACHE_DIR, CollectCacheFiles, &vFiles);
	for(const auto &Entry : vFiles)
	{
		char aPath[IO_MAX_PATH_LENGTH];
		str_format(aPath, sizeof(aPath), "%s/%s", CACHE_DIR, Entry.m_Name.c_str());
		Storage()->RemoveFile(aPath, IStorage::TYPE_SAVE);
	}
} // src_do

void CSharedGunpacks::StatusText(char *pBuf, size_t BufSize) const
{
	if(!g_Config.m_EcSharedGunpacks)
	{
		str_copy(pBuf, "Статус: выключено", BufSize);
		return;
	}
	if(Client()->State() != IClient::STATE_ONLINE)
	{
		str_copy(pBuf, "Статус: зайдите на сервер", BufSize);
		return;
	}
	bool AnyUploading = false;
	for(const auto &State : m_aKinds)
	{
		if(State.m_pUploadRequest)
			AnyUploading = true;
	}
	if(!m_Downloads.empty() || AnyUploading)
	{
		str_format(pBuf, BufSize, "Статус: синхр. (загр.: %d)...", static_cast<int>(m_Downloads.size()));
		return;
	}
	if(!m_LastError.empty())
	{
		str_format(pBuf, BufSize, "Ошибка: %s", m_LastError.c_str());
		return;
	}
	int LoadedCount = 0;
	for(const auto &[Key, Entry] : m_Packs)
	{
		if(Entry.m_Loaded)
			++LoadedCount;
	}
	const int Players = static_cast<int>(m_aKinds[static_cast<int>(EAssetKind::GAME)].m_PlayerHashes.size());
	str_format(pBuf, BufSize, "Активно (игроков: %d, паков: %d)", Players, LoadedCount);
} // src_do

void CSharedGunpacks::UnloadPack(SPackEntry &Entry)
{
	if(!Entry.m_Loaded)
		return;
	for(auto &Tex : Entry.m_aSpriteWeapons)
		Graphics()->UnloadTexture(&Tex);
	for(auto &Tex : Entry.m_aSpriteWeaponProjectiles) // src_do
		Graphics()->UnloadTexture(&Tex);
	for(auto &aMuzzles : Entry.m_aaSpriteWeaponsMuzzles)
		for(auto &Tex : aMuzzles)
			Graphics()->UnloadTexture(&Tex);
	Graphics()->UnloadTexture(&Entry.m_SpriteHookHead);
	Graphics()->UnloadTexture(&Entry.m_SpriteHookChain);
	for(auto &Tex : Entry.m_aSpriteEmoticons)
		Graphics()->UnloadTexture(&Tex);
	for(auto &Tex : Entry.m_aSpriteParticles)
		Graphics()->UnloadTexture(&Tex);
	Entry.m_Loaded = false;
} // src_do

void CSharedGunpacks::UnloadAllPacks()
{
	for(auto &[Key, Entry] : m_Packs)
		UnloadPack(Entry);
	m_Packs.clear();
} // src_do

void CSharedGunpacks::LoadUploadedHashes()
{
	char aRelPath[IO_MAX_PATH_LENGTH];
	str_format(aRelPath, sizeof(aRelPath), "%s/%s", CACHE_DIR, UPLOADED_LIST_FILE);
	IOHANDLE File = Storage()->OpenFile(aRelPath, IOFLAG_READ, IStorage::TYPE_SAVE);
	if(!File)
		return;
	const int64_t FileLen = io_length(File);
	if(FileLen > 0 && FileLen <= 256 * 1024)
	{
		std::string Content(static_cast<size_t>(FileLen), '\0');
		const unsigned ReadBytes = io_read(File, Content.data(), static_cast<unsigned>(FileLen));
		if(ReadBytes == static_cast<unsigned>(FileLen))
		{
			size_t Pos = 0;
			while(Pos < Content.size())
			{
				size_t End = Content.find('\n', Pos);
				if(End == std::string::npos)
					End = Content.size();
				std::string Line = Content.substr(Pos, End - Pos);
				while(!Line.empty() && (Line.back() == '\r' || Line.back() == ' '))
					Line.pop_back();
				if(IsValidHash(Line.c_str()))
					m_UploadedHashes.insert(std::move(Line));
				Pos = End + 1;
			}
		}
	}
	io_close(File);
} // src_do

void CSharedGunpacks::SaveUploadedHashes()
{
	Storage()->CreateFolder(CACHE_DIR, IStorage::TYPE_SAVE);
	char aRelPath[IO_MAX_PATH_LENGTH];
	str_format(aRelPath, sizeof(aRelPath), "%s/%s", CACHE_DIR, UPLOADED_LIST_FILE);
	IOHANDLE File = Storage()->OpenFile(aRelPath, IOFLAG_WRITE, IStorage::TYPE_SAVE);
	if(!File)
		return;
	for(const std::string &Hash : m_UploadedHashes)
	{
		io_write(File, Hash.data(), Hash.size());
		io_write(File, "\n", 1);
	}
	io_close(File);
} // src_do

void CSharedGunpacks::EvictUnusedPacksIfNeeded()
{
	size_t LoadedCount = 0;
	for(const auto &[Key, Entry] : m_Packs)
	{
		if(Entry.m_Loaded)
			++LoadedCount;
	}
	if(LoadedCount <= MAX_LOADED_PACKS)
		return;

	const int64_t IdleCutoff = time_get() - time_freq() * 60;
	while(LoadedCount > MAX_LOADED_PACKS)
	{
		auto OldestIt = m_Packs.end();
		for(auto It = m_Packs.begin(); It != m_Packs.end(); ++It)
		{
			if(!It->second.m_Loaded || It->second.m_LastUsedTime >= IdleCutoff)
				continue;
			if(OldestIt == m_Packs.end() || It->second.m_LastUsedTime < OldestIt->second.m_LastUsedTime)
				OldestIt = It;
		}
		if(OldestIt == m_Packs.end())
			break;
		UnloadPack(OldestIt->second);
		m_Packs.erase(OldestIt);
		--LoadedCount;
	}
} // src_do

std::string CSharedGunpacks::CacheFileFullPath(const std::string &Hash) const
{
	char aRelPath[IO_MAX_PATH_LENGTH];
	char aFullPath[IO_MAX_PATH_LENGTH];
	str_format(aRelPath, sizeof(aRelPath), "%s/%s.png", CACHE_DIR, Hash.c_str());
	Storage()->GetCompletePath(IStorage::TYPE_SAVE, aRelPath, aFullPath, sizeof(aFullPath));
	return aFullPath;
} // src_do

void CSharedGunpacks::StartWorker()
{
	if(m_WorkerThread.joinable())
		return;
	m_WorkerStop = false;
	m_WorkerThread = std::thread(&CSharedGunpacks::WorkerLoop, this);
} // src_do

void CSharedGunpacks::StopWorker()
{
	{
		std::lock_guard<std::mutex> Lock(m_WorkerMutex);
		m_WorkerStop = true;
	}
	m_WorkerCv.notify_all();
	if(m_WorkerThread.joinable())
		m_WorkerThread.join();

	std::lock_guard<std::mutex> Lock(m_WorkerMutex);
	m_DecodeQueue.clear();
	while(!m_ReadyQueue.empty())
	{
		m_ReadyQueue.front().m_Image.Free();
		m_ReadyQueue.pop_front();
	}
	m_PendingDecodeKeys.clear();
} // src_do

void CSharedGunpacks::EnqueueDecodeJob(SDecodeJob &&Job)
{
	{
		std::lock_guard<std::mutex> Lock(m_WorkerMutex);
		if(m_PendingDecodeKeys.count(Job.m_CacheKey) > 0)
			return;
		m_PendingDecodeKeys.insert(Job.m_CacheKey);
		m_DecodeQueue.push_back(std::move(Job));
	}
	m_WorkerCv.notify_one();
} // src_do

void CSharedGunpacks::WorkerLoop()
{
	while(true)
	{
		SDecodeJob Job;
		{
			std::unique_lock<std::mutex> Lock(m_WorkerMutex);
			m_WorkerCv.wait(Lock, [this]() { return m_WorkerStop || !m_DecodeQueue.empty(); });
			if(m_WorkerStop)
				return;
			Job = std::move(m_DecodeQueue.front());
			m_DecodeQueue.pop_front();
		}

		SReadyPack Ready;
		Ready.m_CacheKey = Job.m_CacheKey;
		Ready.m_Hash = Job.m_Hash;
		Ready.m_Kind = Job.m_Kind;
		Ready.m_Ok = false;

		// Load raw bytes from disk on the worker thread if not downloaded just now
		if(Job.m_RawData.empty() && !Job.m_DiskPath.empty())
		{
			IOHANDLE File = io_open(Job.m_DiskPath.c_str(), IOFLAG_READ);
			if(File)
			{
				const int64_t FileLen = io_length(File);
				if(FileLen > 0 && static_cast<size_t>(FileLen) <= MAX_PACK_BYTES)
				{
					Job.m_RawData.resize(static_cast<size_t>(FileLen));
					const unsigned ReadBytes = io_read(File, Job.m_RawData.data(), static_cast<unsigned>(FileLen));
					if(ReadBytes != static_cast<unsigned>(FileLen))
						Job.m_RawData.clear();
				}
				io_close(File);
			}
		}

		if(!Job.m_RawData.empty() && Job.m_RawData.size() <= MAX_PACK_BYTES)
		{
			SHA256_DIGEST Digest = sha256(Job.m_RawData.data(), Job.m_RawData.size());
			char aDigestStr[SHA256_MAXSTRSIZE];
			sha256_str(Digest, aDigestStr, sizeof(aDigestStr));
			if(str_comp_nocase(aDigestStr, Job.m_Hash.c_str()) == 0)
			{
				CByteBufferReader Reader(Job.m_RawData.data(), Job.m_RawData.size());
				int PngliteIncompatible = 0;
				if(CImageLoader::LoadPng(Reader, "shared_pack", Ready.m_Image, PngliteIncompatible))
				{
					Ready.m_Ok = true;
					if(Job.m_SaveToDisk && !Job.m_DiskPath.empty())
					{
						IOHANDLE File = io_open(Job.m_DiskPath.c_str(), IOFLAG_WRITE);
						if(File)
						{
							io_write(File, Job.m_RawData.data(), Job.m_RawData.size());
							io_close(File);
							std::lock_guard<std::mutex> Lock(m_WorkerMutex);
							m_NeedsTrimCache = true;
						}
					}
				}
			}
		}

		std::lock_guard<std::mutex> Lock(m_WorkerMutex);
		if(m_WorkerStop)
		{
			Ready.m_Image.Free();
			return;
		}
		m_ReadyQueue.push_back(std::move(Ready));
	}
} // src_do

bool CSharedGunpacks::UploadPackImage(SPackEntry &Entry, EAssetKind Kind, CImageInfo &ImgInfo)
{
	const std::optional<CImageInfo> Fallback = std::nullopt;
	Entry.m_Kind = Kind;

	if(Kind == EAssetKind::GAME)
	{
		const CDataSprite *pCheck = &g_pData->m_aSprites[SPRITE_HEALTH_FULL];
		if(!Graphics()->CheckImageDivisibility("shared_game", ImgInfo, pCheck->m_pSet->m_Gridx, pCheck->m_pSet->m_Gridy, true) ||
			!Graphics()->IsImageFormatRgba("shared_game", ImgInfo))
			return false;

		Entry.m_SpriteHookChain = Graphics()->LoadSpriteTexture(ImgInfo, Fallback, &g_pData->m_aSprites[SPRITE_HOOK_CHAIN]);
		Entry.m_SpriteHookHead = Graphics()->LoadSpriteTexture(ImgInfo, Fallback, &g_pData->m_aSprites[SPRITE_HOOK_HEAD]);

		Entry.m_aSpriteWeapons[WEAPON_HAMMER] = Graphics()->LoadSpriteTexture(ImgInfo, Fallback, &g_pData->m_aSprites[SPRITE_WEAPON_HAMMER_BODY]);
		Entry.m_aSpriteWeapons[WEAPON_GUN] = Graphics()->LoadSpriteTexture(ImgInfo, Fallback, &g_pData->m_aSprites[SPRITE_WEAPON_GUN_BODY]);
		Entry.m_aSpriteWeapons[WEAPON_SHOTGUN] = Graphics()->LoadSpriteTexture(ImgInfo, Fallback, &g_pData->m_aSprites[SPRITE_WEAPON_SHOTGUN_BODY]);
		Entry.m_aSpriteWeapons[WEAPON_GRENADE] = Graphics()->LoadSpriteTexture(ImgInfo, Fallback, &g_pData->m_aSprites[SPRITE_WEAPON_GRENADE_BODY]);
		Entry.m_aSpriteWeapons[WEAPON_LASER] = Graphics()->LoadSpriteTexture(ImgInfo, Fallback, &g_pData->m_aSprites[SPRITE_WEAPON_LASER_BODY]);
		Entry.m_aSpriteWeapons[WEAPON_NINJA] = Graphics()->LoadSpriteTexture(ImgInfo, Fallback, &g_pData->m_aSprites[SPRITE_WEAPON_NINJA_BODY]);
		Entry.m_aSpriteWeaponProjectiles[WEAPON_GUN] = Graphics()->LoadSpriteTexture(ImgInfo, Fallback, &g_pData->m_aSprites[SPRITE_WEAPON_GUN_PROJ]); // src_do
		Entry.m_aSpriteWeaponProjectiles[WEAPON_SHOTGUN] = Graphics()->LoadSpriteTexture(ImgInfo, Fallback, &g_pData->m_aSprites[SPRITE_WEAPON_SHOTGUN_PROJ]); // src_do
		Entry.m_aSpriteWeaponProjectiles[WEAPON_GRENADE] = Graphics()->LoadSpriteTexture(ImgInfo, Fallback, &g_pData->m_aSprites[SPRITE_WEAPON_GRENADE_PROJ]); // src_do
		Entry.m_aSpriteWeaponProjectiles[WEAPON_LASER] = Graphics()->LoadSpriteTexture(ImgInfo, Fallback, &g_pData->m_aSprites[SPRITE_WEAPON_LASER_PROJ]); // src_do

		for(int i = 0; i < 3; ++i)
		{
			Entry.m_aaSpriteWeaponsMuzzles[WEAPON_GUN][i] = Graphics()->LoadSpriteTexture(ImgInfo, Fallback, &g_pData->m_aSprites[SPRITE_WEAPON_GUN_MUZZLE1 + i]);
			Entry.m_aaSpriteWeaponsMuzzles[WEAPON_SHOTGUN][i] = Graphics()->LoadSpriteTexture(ImgInfo, Fallback, &g_pData->m_aSprites[SPRITE_WEAPON_SHOTGUN_MUZZLE1 + i]);
			Entry.m_aaSpriteWeaponsMuzzles[WEAPON_NINJA][i] = Graphics()->LoadSpriteTexture(ImgInfo, Fallback, &g_pData->m_aSprites[SPRITE_WEAPON_NINJA_MUZZLE1 + i]);
		}
	}
	else if(Kind == EAssetKind::EMOTICONS)
	{
		const CDataSprite *pCheck = &g_pData->m_aSprites[SPRITE_OOP];
		if(!Graphics()->CheckImageDivisibility("shared_emoticons", ImgInfo, pCheck->m_pSet->m_Gridx, pCheck->m_pSet->m_Gridy, true) ||
			!Graphics()->IsImageFormatRgba("shared_emoticons", ImgInfo))
			return false;

		for(int i = 0; i < 16; ++i)
			Entry.m_aSpriteEmoticons[i] = Graphics()->LoadSpriteTexture(ImgInfo, Fallback, &g_pData->m_aSprites[SPRITE_OOP + i]);
	}
	else if(Kind == EAssetKind::PARTICLES)
	{
		const CDataSprite *pCheck = &g_pData->m_aSprites[SPRITE_PART_SLICE];
		if(!Graphics()->CheckImageDivisibility("shared_particles", ImgInfo, pCheck->m_pSet->m_Gridx, pCheck->m_pSet->m_Gridy, true) ||
			!Graphics()->IsImageFormatRgba("shared_particles", ImgInfo))
			return false;

		Entry.m_aSpriteParticles[0] = Graphics()->LoadSpriteTexture(ImgInfo, Fallback, &g_pData->m_aSprites[SPRITE_PART_SLICE]);
		Entry.m_aSpriteParticles[1] = Graphics()->LoadSpriteTexture(ImgInfo, Fallback, &g_pData->m_aSprites[SPRITE_PART_BALL]);
		for(int i = 0; i < 3; ++i)
			Entry.m_aSpriteParticles[2 + i] = Graphics()->LoadSpriteTexture(ImgInfo, Fallback, &g_pData->m_aSprites[SPRITE_PART_SPLAT01 + i]);
		Entry.m_aSpriteParticles[5] = Graphics()->LoadSpriteTexture(ImgInfo, Fallback, &g_pData->m_aSprites[SPRITE_PART_SMOKE]);
		Entry.m_aSpriteParticles[6] = Graphics()->LoadSpriteTexture(ImgInfo, Fallback, &g_pData->m_aSprites[SPRITE_PART_SHELL]);
		Entry.m_aSpriteParticles[7] = Graphics()->LoadSpriteTexture(ImgInfo, Fallback, &g_pData->m_aSprites[SPRITE_PART_EXPL01]);
		Entry.m_aSpriteParticles[8] = Graphics()->LoadSpriteTexture(ImgInfo, Fallback, &g_pData->m_aSprites[SPRITE_PART_AIRJUMP]);
		Entry.m_aSpriteParticles[9] = Graphics()->LoadSpriteTexture(ImgInfo, Fallback, &g_pData->m_aSprites[SPRITE_PART_HIT01]);
	}

	Entry.m_Loaded = true;
	Entry.m_Failed = false;
	Entry.m_LastUsedTime = time_get();
	return true;
} // src_do

void CSharedGunpacks::ProcessReadyPacks()
{
	SReadyPack Ready;
	bool HasReady = false;
	bool ShouldTrim = false;
	{
		std::lock_guard<std::mutex> Lock(m_WorkerMutex);
		if(!m_ReadyQueue.empty())
		{
			Ready = std::move(m_ReadyQueue.front());
			m_ReadyQueue.pop_front();
			m_PendingDecodeKeys.erase(Ready.m_CacheKey);
			HasReady = true;
		}
		else if(m_NeedsTrimCache)
		{
			m_NeedsTrimCache = false;
			ShouldTrim = true;
		}
	}

	if(HasReady)
	{
		// Upload at most 1 decoded pack per frame to avoid micro-freezes
		bool Uploaded = false;
		if(Ready.m_Ok)
		{
			SPackEntry Entry;
			if(UploadPackImage(Entry, Ready.m_Kind, Ready.m_Image))
			{
				m_Packs[Ready.m_CacheKey] = std::move(Entry);
				EvictUnusedPacksIfNeeded(); // src_do
				Uploaded = true;
			}
		}
		Ready.m_Image.Free();

		if(!Uploaded)
		{
			SPackEntry Failed;
			Failed.m_Kind = Ready.m_Kind;
			Failed.m_Failed = true;
			// src_do: deterministic decode/format failure — back off 60s instead of spamming
			Failed.m_RetryAfterTime = time_get() + time_freq() * 60;
			m_Packs[Ready.m_CacheKey] = std::move(Failed);
		}
	}
	else if(ShouldTrim)
	{
		TrimCacheIfNeeded();
	}
} // src_do

bool CSharedGunpacks::TryQueuePackFromDisk(EAssetKind Kind, const std::string &Hash)
{
	char aRelPath[IO_MAX_PATH_LENGTH];
	str_format(aRelPath, sizeof(aRelPath), "%s/%s.png", CACHE_DIR, Hash.c_str());
	if(!Storage()->FileExists(aRelPath, IStorage::TYPE_SAVE))
		return false;

	SDecodeJob Job;
	Job.m_CacheKey = PackCacheKey(Kind, Hash);
	Job.m_Hash = Hash;
	Job.m_DiskPath = CacheFileFullPath(Hash);
	Job.m_Kind = Kind;
	Job.m_SaveToDisk = false;
	EnqueueDecodeJob(std::move(Job));
	return true;
} // src_do

void CSharedGunpacks::TrimCacheIfNeeded()
{
	std::vector<SDirEntry> vFiles;
	Storage()->ListDirectory(IStorage::TYPE_SAVE, CACHE_DIR, CollectCacheFiles, &vFiles);

	uint64_t TotalBytes = 0;
	for(auto &Entry : vFiles)
	{
		char aFullPath[IO_MAX_PATH_LENGTH];
		char aRelPath[IO_MAX_PATH_LENGTH];
		str_format(aRelPath, sizeof(aRelPath), "%s/%s", CACHE_DIR, Entry.m_Name.c_str());
		Storage()->GetCompletePath(IStorage::TYPE_SAVE, aRelPath, aFullPath, sizeof(aFullPath));
		time_t Created = 0;
		{
			std::error_code Ec;
			const auto FileTime = std::filesystem::last_write_time(aFullPath, Ec);
			if(!Ec)
			{
				const auto SystemTime = std::chrono::time_point_cast<std::chrono::system_clock::duration>(FileTime - std::filesystem::file_time_type::clock::now() + std::chrono::system_clock::now());
				Entry.m_Modified = std::chrono::system_clock::to_time_t(SystemTime);
				Created = Entry.m_Modified;
			}
		}
		IOHANDLE File = io_open(aFullPath, IOFLAG_READ);
		if(File)
		{
			Entry.m_Size = static_cast<uint64_t>(io_length(File));
			io_close(File);
		}
		TotalBytes += Entry.m_Size;
	}

	const uint64_t MaxBytes = static_cast<uint64_t>(std::max(8, g_Config.m_EcSharedGunpacksMaxCacheMb)) * 1024ULL * 1024ULL;
	if(TotalBytes <= MaxBytes)
		return;

	std::sort(vFiles.begin(), vFiles.end(), [](const SDirEntry &A, const SDirEntry &B) {
		return A.m_Modified < B.m_Modified;
	});

	for(const auto &Entry : vFiles)
	{
		if(TotalBytes <= MaxBytes)
			break;
		char aRelPath[IO_MAX_PATH_LENGTH];
		str_format(aRelPath, sizeof(aRelPath), "%s/%s", CACHE_DIR, Entry.m_Name.c_str());
		if(Storage()->RemoveFile(aRelPath, IStorage::TYPE_SAVE))
		{
			TotalBytes = TotalBytes > Entry.m_Size ? TotalBytes - Entry.m_Size : 0;
		}
	}
} // src_do

void CSharedGunpacks::RefreshLocalPack(SKindState &State)
{
	const char *pAsset = KindAssetConfig(State.m_Kind);
	const std::string AssetName = pAsset && pAsset[0] ? pAsset : "default";
	const char *pDir = KindDirectory(State.m_Kind);
	const char *pFilename = KindFilename(State.m_Kind);
	const int64_t Now = time_get();

	char aCandidates[3][IO_MAX_PATH_LENGTH];
	str_format(aCandidates[0], sizeof(aCandidates[0]), "assets/%s/%s.png", pDir, AssetName.c_str());
	str_format(aCandidates[1], sizeof(aCandidates[1]), "assets/%s/%s/%s", pDir, AssetName.c_str(), pFilename);
	str_copy(aCandidates[2], pFilename, sizeof(aCandidates[2]));

	const char *pFoundPath = nullptr;
	char aFullPath[IO_MAX_PATH_LENGTH];
	time_t FileModified = 0;
	uint64_t FileSize = 0;

	for(int i = 0; i < 3; ++i)
	{
		if(AssetName == "default" && i < 2)
			continue;
		IOHANDLE File = Storage()->OpenFile(aCandidates[i], IOFLAG_READ, IStorage::TYPE_ALL, aFullPath, sizeof(aFullPath));
		if(File)
		{
			FileSize = static_cast<uint64_t>(io_length(File));
			io_close(File);
			time_t Created = 0;
			{
			std::error_code Ec;
			const auto FileTime = std::filesystem::last_write_time(aFullPath, Ec);
			if(!Ec)
			{
				const auto SystemTime = std::chrono::time_point_cast<std::chrono::system_clock::duration>(FileTime - std::filesystem::file_time_type::clock::now() + std::chrono::system_clock::now());
				FileModified = std::chrono::system_clock::to_time_t(SystemTime);
				Created = FileModified;
			}
		}
			pFoundPath = aCandidates[i];
			break;
		}
	}

	const bool AssetChanged = (AssetName != State.m_LocalAssetName) ||
		State.m_LocalHash.empty() ||
		(FileModified != State.m_LocalFileTime) ||
		(FileSize != State.m_LocalFileSize);
	// src_do: explicitly broadcast "default" when switching back to built-in textures
	if(AssetName == "default")
	{
		if(State.m_LocalAssetName != "default" || State.m_LocalHash != "default")
		{
			State.m_LocalAssetName = "default";
			State.m_LocalHash = "default";
			State.m_LocalFileTime = 0;
			State.m_LocalFileSize = 0;
			State.m_NeedsHeartbeatSync = true;
			State.m_NextHeartbeatTime = 0;
			m_PendingRevisionBroadcast = true;
		}
		return;
	}
	const bool NeedsUpload = g_Config.m_EcSharedGunpacksUpload &&
		!State.m_LocalHash.empty() &&
		m_UploadedHashes.count(State.m_LocalHash) == 0 &&
		Now >= State.m_NextUploadRetryTime &&
		!State.m_pUploadRequest;

	if(!AssetChanged && !NeedsUpload)
		return;

	State.m_LocalAssetName = AssetName;
	State.m_LocalFileTime = FileModified;
	State.m_LocalFileSize = FileSize;

	void *pData = nullptr;
	unsigned DataLen = 0;
	if(pFoundPath)
		Storage()->ReadFile(pFoundPath, IStorage::TYPE_ALL, &pData, &DataLen);

	if(!pData || DataLen == 0)
		return;

	if(DataLen <= MAX_PACK_BYTES)
	{
		SHA256_DIGEST Digest = sha256(pData, DataLen);
		char aHash[SHA256_MAXSTRSIZE];
		sha256_str(Digest, aHash, sizeof(aHash));
		const bool HashChanged = (State.m_LocalHash != aHash);
		State.m_LocalHash = aHash;
		if(HashChanged)
		{
			State.m_NextUploadRetryTime = 0;
			State.m_NextHeartbeatTime = 0;
		}
		if(g_Config.m_EcSharedGunpacksUpload)
		{
			if(m_UploadedHashes.count(State.m_LocalHash) == 0)
				StartUploadIfNeeded(State, static_cast<const uint8_t *>(pData), DataLen, State.m_LocalHash);
			else if(HashChanged)
			{
				State.m_NeedsHeartbeatSync = true; // src_do
				State.m_NextHeartbeatTime = 0;
				m_PendingRevisionBroadcast = true; // src_do
			}
		}
	}
	free(pData);
} // src_do

void CSharedGunpacks::StartUploadIfNeeded(SKindState &State, const uint8_t *pData, size_t DataSize, const std::string &Hash)
{
	if(m_UploadedHashes.count(Hash) > 0 || State.m_pUploadRequest)
		return;

	char aUrl[512];
	str_format(aUrl, sizeof(aUrl), "%s/api/pack/%s", API_URL, Hash.c_str());

	std::shared_ptr<IHttpRequest> pReq = HttpPost(aUrl, pData, DataSize);
	pReq->Header("Content-Type: image/png");
	pReq->FailOnErrorStatus(false);
	pReq->Timeout(CTimeout{5000, 20000, 1000, 10});
	pReq->WriteToMemory();
	pReq->LogProgress(HTTPLOG::FAILURE);
	Http()->Run(pReq);

	State.m_pUploadRequest = std::move(pReq);
	State.m_PendingUploadHash = Hash;
} // src_do

void CSharedGunpacks::SendHeartbeat(SKindState &State)
{
	if(!g_Config.m_EcSharedGunpacksUpload || State.m_LocalHash.empty() || State.m_pHeartbeatRequest)
		return;

	const std::string ServerAddr = CurrentServerAddress();
	if(ServerAddr.empty())
		return;

	const char *pLocalName = LocalPlayerName();
	if(!pLocalName || !pLocalName[0])
		return;

	const std::string ServerKey = KindServerKey(State.m_Kind, ServerAddr);

	char aUrl[512];
	str_format(aUrl, sizeof(aUrl), "%s/api/heartbeat", API_URL);

	char aJson[1024];
	str_format(aJson, sizeof(aJson),
		"{\"server\":\"%s\",\"name\":\"%s\",\"hash\":\"%s\"}",
		EscapeJsonString(ServerKey.c_str()).c_str(),
		EscapeJsonString(pLocalName).c_str(),
		State.m_LocalHash.c_str());

	std::shared_ptr<IHttpRequest> pReq = HttpPostJson(aUrl, aJson);
	pReq->FailOnErrorStatus(false);
	pReq->Timeout(CTimeout{5000, 10000, 500, 5});
	pReq->WriteToMemory();
	pReq->LogProgress(HTTPLOG::NONE);
	Http()->Run(pReq);

	State.m_pHeartbeatRequest = std::move(pReq);
	State.m_LastLocalName = pLocalName;

	// src_do: queue dummy heartbeat to run strictly AFTER main heartbeat completes
	// (prevents parallel S3 read-modify-write race where dummy overwrites main tee's new hash)
	const char *pDummyName = DummyPlayerName();
	if(pDummyName && pDummyName[0] && str_comp(pDummyName, pLocalName) != 0)
	{
		State.m_PendingDummyName = pDummyName;
		State.m_PendingDummyHash = State.m_LocalHash;
	}
	else
	{
		State.m_PendingDummyName.clear();
		State.m_PendingDummyHash.clear();
		if(!pDummyName)
			State.m_LastDummyName.clear();
	}
} // src_do

void CSharedGunpacks::PollPlayers(SKindState &State)
{
	if(!g_Config.m_EcSharedGunpacksOthers || State.m_pPlayersRequest)
		return;

	const std::string ServerAddr = CurrentServerAddress();
	if(ServerAddr.empty())
		return;

	const std::string ServerKey = KindServerKey(State.m_Kind, ServerAddr);
	char aEncodedServer[256];
	EscapeUrl(aEncodedServer, ServerKey.c_str());

	char aUrl[512];
	str_format(aUrl, sizeof(aUrl), "%s/api/players?server=%s", API_URL, aEncodedServer);

	std::shared_ptr<IHttpRequest> pReq = HttpGet(aUrl);
	pReq->FailOnErrorStatus(false);
	pReq->Timeout(CTimeout{5000, 10000, 500, 5});
	pReq->LogProgress(HTTPLOG::NONE);
	Http()->Run(pReq);

	State.m_pPlayersRequest = std::move(pReq);
} // src_do

void CSharedGunpacks::StartDownload(EAssetKind Kind, const std::string &Hash)
{
	if(!IsValidHash(Hash.c_str()))
		return;

	const std::string CacheKey = PackCacheKey(Kind, Hash);
	if(m_Downloads.count(CacheKey) > 0)
		return;
	{
		std::lock_guard<std::mutex> Lock(m_WorkerMutex);
		if(m_PendingDecodeKeys.count(CacheKey) > 0)
			return;
	}

	auto ExistingIt = m_Packs.find(CacheKey);
	if(ExistingIt != m_Packs.end())
	{
		if(ExistingIt->second.m_Loaded)
			return;
		if(ExistingIt->second.m_Failed && time_get() < ExistingIt->second.m_RetryAfterTime)
			return;
	}

	if(TryQueuePackFromDisk(Kind, Hash))
		return;

	char aUrl[512];
	str_format(aUrl, sizeof(aUrl), "%s/api/pack/%s", API_URL, Hash.c_str());

	std::shared_ptr<IHttpRequest> pReq = HttpGet(aUrl);
	pReq->FailOnErrorStatus(false);
	pReq->MaxResponseSize(MAX_PACK_BYTES);
	pReq->Timeout(CTimeout{5000, 20000, 1000, 10});
	pReq->LogProgress(HTTPLOG::FAILURE);
	Http()->Run(pReq);

	SDownloadJob Job;
	Job.m_Hash = Hash;
	Job.m_Kind = Kind;
	Job.m_pRequest = std::move(pReq);
	m_Downloads.emplace(CacheKey, std::move(Job));
} // src_do

void CSharedGunpacks::ProcessRequests()
{
	for(auto &State : m_aKinds)
	{
		if(State.m_pUploadRequest && State.m_pUploadRequest->Done())
		{
			const EHttpState ReqState = State.m_pUploadRequest->State();
			const int Status = (ReqState == EHttpState::DONE) ? State.m_pUploadRequest->StatusCode() : 0;
			if(ReqState == EHttpState::DONE && Status >= 200 && Status < 300)
			{
				if(m_UploadedHashes.insert(State.m_PendingUploadHash).second)
					SaveUploadedHashes(); // src_do
				m_LastError.clear();
				State.m_NeedsHeartbeatSync = true; // src_do
				State.m_NextHeartbeatTime = 0;
				// src_do: wait until heartbeat saves the new hash before broadcasting revision
				m_PendingRevisionBroadcast = true;
			}
			else
			{
				char aErr[64];
				if(ReqState == EHttpState::DONE)
					str_format(aErr, sizeof(aErr), "upload HTTP %d", Status);
				else
					str_format(aErr, sizeof(aErr), "upload ошибка сети (%d)", static_cast<int>(ReqState));
				m_LastError = aErr;
				State.m_NextUploadRetryTime = time_get() + time_freq() * 5;
			}
			State.m_pUploadRequest.reset();
			State.m_PendingUploadHash.clear();
		}

		if(State.m_pHeartbeatRequest && State.m_pHeartbeatRequest->Done())
		{
			const EHttpState ReqState = State.m_pHeartbeatRequest->State();
			const int Status = (ReqState == EHttpState::DONE) ? State.m_pHeartbeatRequest->StatusCode() : 0;
			const bool MainHbOk = (ReqState == EHttpState::DONE && Status >= 200 && Status < 300);
			if(MainHbOk)
			{
				State.m_NeedsHeartbeatSync = false; // src_do
				m_LastError.clear();
			}
			else
			{
				char aErr[64];
				if(ReqState == EHttpState::DONE)
					str_format(aErr, sizeof(aErr), "heartbeat HTTP %d", Status);
				else
					str_format(aErr, sizeof(aErr), "heartbeat ошибка сети (%d)", static_cast<int>(ReqState));
				m_LastError = aErr;
				// src_do: retry quickly on transient failure so pack stays registered
				State.m_NextHeartbeatTime = time_get() + time_freq() * 5;
			}
			State.m_pHeartbeatRequest.reset();

			// src_do: now main tee is saved in S3 — send dummy heartbeat sequentially
			if(MainHbOk && !State.m_PendingDummyName.empty() && !State.m_PendingDummyHash.empty() && !State.m_pDummyHeartbeatRequest)
			{
				const std::string ServerAddr = CurrentServerAddress();
				if(!ServerAddr.empty())
				{
					const std::string ServerKey = KindServerKey(State.m_Kind, ServerAddr);
					char aUrl[512];
					str_format(aUrl, sizeof(aUrl), "%s/api/heartbeat", API_URL);
					char aDummyJson[1024];
					str_format(aDummyJson, sizeof(aDummyJson),
						"{\"server\":\"%s\",\"name\":\"%s\",\"hash\":\"%s\"}",
						EscapeJsonString(ServerKey.c_str()).c_str(),
						EscapeJsonString(State.m_PendingDummyName.c_str()).c_str(),
						State.m_PendingDummyHash.c_str());

					std::shared_ptr<IHttpRequest> pDummyReq = HttpPostJson(aUrl, aDummyJson);
					pDummyReq->FailOnErrorStatus(false);
					pDummyReq->Timeout(CTimeout{5000, 10000, 500, 5});
					pDummyReq->WriteToMemory();
					pDummyReq->LogProgress(HTTPLOG::NONE);
					Http()->Run(pDummyReq);

					State.m_pDummyHeartbeatRequest = std::move(pDummyReq);
					State.m_LastDummyName = State.m_PendingDummyName;
				}
				State.m_PendingDummyName.clear();
				State.m_PendingDummyHash.clear();
			}
		}

		if(State.m_pDummyHeartbeatRequest && State.m_pDummyHeartbeatRequest->Done()) // src_do
		{
			const EHttpState ReqState = State.m_pDummyHeartbeatRequest->State();
			const int Status = (ReqState == EHttpState::DONE) ? State.m_pDummyHeartbeatRequest->StatusCode() : 0;
			if(!(ReqState == EHttpState::DONE && Status >= 200 && Status < 300))
				State.m_NextHeartbeatTime = time_get() + time_freq() * 5;
			State.m_pDummyHeartbeatRequest.reset();
		}

		if(State.m_pPlayersRequest && State.m_pPlayersRequest->Done())
		{
			const EHttpState ReqState = State.m_pPlayersRequest->State();
			const int Status = (ReqState == EHttpState::DONE) ? State.m_pPlayersRequest->StatusCode() : 0;
			if(ReqState == EHttpState::DONE && Status >= 200 && Status < 300)
			{
				json_value *pRoot = State.m_pPlayersRequest->ResultJson();
				if(pRoot && pRoot->type == json_object)
				{
					const json_value *pPlayers = json_object_get(pRoot, "players");
					if(pPlayers && pPlayers->type == json_array)
					{
						// src_do: merge instead of clearing so known textures stay persistently applied
						const char *pLocalName = LocalPlayerName();
						const int Count = json_array_length(pPlayers);
						for(int i = 0; i < Count; ++i)
						{
							const json_value *pItem = json_array_get(pPlayers, i);
							if(!pItem || pItem->type != json_object)
								continue;
							const char *pName = json_string_get(json_object_get(pItem, "name"));
							const char *pHash = json_string_get(json_object_get(pItem, "hash"));
							if(pName && pName[0] && IsDefaultToken(pHash)) // src_do
							{
								State.m_PlayerHashes[pName] = "default";
								State.m_LastLoadedPlayerHashes.erase(pName);
							}
							else if(pName && pName[0] && IsValidHash(pHash))
							{
								State.m_PlayerHashes[pName] = pHash;
								if(!pLocalName || str_comp(pName, pLocalName) != 0)
									StartDownload(State.m_Kind, pHash);
							}
						}
					}
				}
				if(pRoot)
					json_value_free(pRoot);
			}
			else
			{
				char aErr[64];
				if(ReqState == EHttpState::DONE)
					str_format(aErr, sizeof(aErr), "players HTTP %d", Status);
				else
					str_format(aErr, sizeof(aErr), "players ошибка сети (%d)", static_cast<int>(ReqState));
				m_LastError = aErr;
			}
			State.m_pPlayersRequest.reset();
		}
	}

	for(auto It = m_Downloads.begin(); It != m_Downloads.end();)
	{
		if(!It->second.m_pRequest->Done())
		{
			++It;
			continue;
		}

		const std::string CacheKey = It->first;
		const std::string Hash = It->second.m_Hash;
		const EAssetKind Kind = It->second.m_Kind;
		const EHttpState ReqState = It->second.m_pRequest->State();
		const int Status = (ReqState == EHttpState::DONE) ? It->second.m_pRequest->StatusCode() : 0;
		bool Loaded = false;

		if(ReqState == EHttpState::DONE && Status >= 200 && Status < 300)
		{
			unsigned char *pResult = nullptr;
			size_t ResultLen = 0;
			It->second.m_pRequest->Result(&pResult, &ResultLen);
			if(pResult && ResultLen > 0 && ResultLen <= MAX_PACK_BYTES)
			{
				SDecodeJob Job;
				Job.m_CacheKey = CacheKey;
				Job.m_Hash = Hash;
				Job.m_DiskPath = CacheFileFullPath(Hash);
				Job.m_Kind = Kind;
				Job.m_RawData.assign(pResult, pResult + ResultLen);
				Job.m_SaveToDisk = true;
				EnqueueDecodeJob(std::move(Job));
				Loaded = true;
			}
		}

		if(!Loaded)
		{
			const bool HardFail = (ReqState == EHttpState::DONE && (Status == 404 || Status == 400 || Status == 413 || (Status >= 200 && Status < 300)));
			SPackEntry Failed;
			Failed.m_Kind = Kind;
			Failed.m_Failed = true;
			Failed.m_RetryAfterTime = time_get() + time_freq() * (HardFail ? 60 : 5); // src_do
			m_Packs[CacheKey] = std::move(Failed);
		}

		It = m_Downloads.erase(It);
	}
} // src_do

void CSharedGunpacks::AbortAllRequests()
{
	for(auto &State : m_aKinds)
	{
		if(State.m_pUploadRequest)
		{
			State.m_pUploadRequest->Abort();
			State.m_pUploadRequest.reset();
		}
		if(State.m_pHeartbeatRequest)
		{
			State.m_pHeartbeatRequest->Abort();
			State.m_pHeartbeatRequest.reset();
		}
		if(State.m_pDummyHeartbeatRequest) // src_do
		{
			State.m_pDummyHeartbeatRequest->Abort();
			State.m_pDummyHeartbeatRequest.reset();
		}
		if(State.m_pPlayersRequest)
		{
			State.m_pPlayersRequest->Abort();
			State.m_pPlayersRequest.reset();
		}
	}
	for(auto &[Key, Job] : m_Downloads)
	{
		if(Job.m_pRequest)
			Job.m_pRequest->Abort();
	}
	m_Downloads.clear();
} // src_do

void CSharedGunpacks::OnRender()
{
	if(!g_Config.m_EcSharedGunpacks)
		return;

	ProcessReadyPacks(); // src_do
	ProcessRequests();

	if(Client()->State() != IClient::STATE_ONLINE)
		return;

	const std::string ServerAddr = CurrentServerAddress();
	if(ServerAddr != m_LastServerAddr)
	{
		m_LastServerAddr = ServerAddr;
		m_SeenClientRevisions.clear(); // src_do
		for(auto &State : m_aKinds)
		{
			State.m_PlayerHashes.clear();
			State.m_LastLoadedPlayerHashes.clear(); // src_do
			State.m_NextHeartbeatTime = 0;
			State.m_NextPollTime = 0;
		}
	}

	const int64_t Now = time_get();
	const int64_t Freq = time_freq();
	const char *pLocalName = LocalPlayerName();

	// src_do: detect other DOClient players and pack-revision changes directly from DDNet snapshots (0 HTTP cost)
	bool HasTaggedDOClientPeer = false;
	bool PeerRevisionChanged = false;
	for(int i = 0; i < MAX_CLIENTS; ++i)
	{
		if(i == GameClient()->m_Snap.m_LocalClientId || i == GameClient()->m_aLocalIds[0] || i == GameClient()->m_aLocalIds[1])
			continue;
		if(!GameClient()->m_Snap.m_apPlayerInfos[i])
		{
			m_SeenClientRevisions.erase(i);
			continue;
		}
		const unsigned int BodyTag = (unsigned int)GameClient()->m_aClients[i].m_ColorBody >> 24;
		const unsigned int FeetTag = (unsigned int)GameClient()->m_aClients[i].m_ColorFeet >> 24;
		if(BodyTag == 7 && FeetTag == 0)
		{
			HasTaggedDOClientPeer = true;
			const uint32_t Rev = ((unsigned int)GameClient()->m_aClients[i].m_ColorFeet) & 0x3u;
			auto It = m_SeenClientRevisions.find(i);
			if(It == m_SeenClientRevisions.end() || It->second != Rev)
			{
				m_SeenClientRevisions[i] = Rev;
				PeerRevisionChanged = true;
			}
		}
		else
		{
			m_SeenClientRevisions.erase(i);
		}
	}

	if(PeerRevisionChanged)
	{
		for(auto &State : m_aKinds)
			State.m_NextPollTime = 0;
	}

	// src_do: if any tagged DOClient peer isn't in m_PlayerHashes yet, retry polling faster (5s instead of 40s)
	bool HasUnresolvedDOClientPeer = false;
	const SKindState &GameState = m_aKinds[static_cast<int>(EAssetKind::GAME)];
	for(int i = 0; i < MAX_CLIENTS; ++i)
	{
		if(i == GameClient()->m_Snap.m_LocalClientId || i == GameClient()->m_aLocalIds[0] || i == GameClient()->m_aLocalIds[1])
			continue;
		if(!GameClient()->m_Snap.m_apPlayerInfos[i])
			continue;
		const unsigned int BodyTag = (unsigned int)GameClient()->m_aClients[i].m_ColorBody >> 24;
		const unsigned int FeetTag = (unsigned int)GameClient()->m_aClients[i].m_ColorFeet >> 24;
		if(BodyTag == 7 && FeetTag == 0)
		{
			const char *pPeerName = GameClient()->m_aClients[i].m_aName;
			if(pPeerName && pPeerName[0] && GameState.m_PlayerHashes.find(pPeerName) == GameState.m_PlayerHashes.end())
			{
				HasUnresolvedDOClientPeer = true;
				break;
			}
		}
	}

	const bool HasOtherDOClientPlayers = HasTaggedDOClientPeer || (GameState.m_PlayerHashes.size() > 1); // src_do

	for(auto &State : m_aKinds)
	{
		if(!IsKindEnabled(State.m_Kind))
			continue;

		// src_do: completely skip everything for emoticons/particles when no other DOClient player is present
		if(State.m_Kind != EAssetKind::GAME && !HasOtherDOClientPlayers)
		{
			State.m_NextHeartbeatTime = 0;
			State.m_NextPollTime = 0;
			continue;
		}

		const char *pCurAsset = KindAssetConfig(State.m_Kind);
		if(pCurAsset && str_comp(State.m_LocalAssetName.c_str(), pCurAsset[0] ? pCurAsset : "default") != 0)
			State.m_NextLocalCheckTime = 0;

		if(Now >= State.m_NextLocalCheckTime)
		{
			RefreshLocalPack(State);
			State.m_NextLocalCheckTime = Now + Freq * 2;
		}

		if(pLocalName && str_comp(State.m_LastLocalName.c_str(), pLocalName) != 0)
			State.m_NextHeartbeatTime = 0;
		const char *pDummyName = DummyPlayerName(); // src_do
		const char *pSafeDummyName = pDummyName ? pDummyName : "";
		if(str_comp(State.m_LastDummyName.c_str(), pSafeDummyName) != 0)
			State.m_NextHeartbeatTime = 0;

		// src_do: wait for pending upload to finish before heartbeating; keep interval below backend TTL (60s)
		if(HasOtherDOClientPlayers && !State.m_pUploadRequest && Now >= State.m_NextHeartbeatTime)
		{
			SendHeartbeat(State);
			State.m_NextHeartbeatTime = Now + Freq * 45;
		}

		// src_do: poll every 5s only while a newly joined DOClient peer isn't resolved yet, otherwise every 40s
		if(HasOtherDOClientPlayers && Now >= State.m_NextPollTime)
		{
			PollPlayers(State);
			State.m_NextPollTime = Now + Freq * (HasUnresolvedDOClientPeer ? 5 : 40);
		}

		// src_do: prune sticky hashes only when a player actually leaves the server
		for(auto It = State.m_PlayerHashes.begin(); It != State.m_PlayerHashes.end();)
		{
			bool StillOnline = false;
			const char *pTracked = It->first.c_str();
			for(int i = 0; i < MAX_CLIENTS; ++i)
			{
				if(!GameClient()->m_Snap.m_apPlayerInfos[i])
					continue;
				const char *pSlotName = GameClient()->m_aClients[i].m_aName;
				if(pSlotName && pSlotName[0] && str_comp(pSlotName, pTracked) == 0)
				{
					StillOnline = true;
					break;
				}
			}
			if(StillOnline)
				++It;
			else
			{
				State.m_LastLoadedPlayerHashes.erase(It->first); // src_do
				It = State.m_PlayerHashes.erase(It);
			}
		}
	}

	// src_do: push our invisible 2-bit revision ONLY after every enabled upload & heartbeat returned 2xx OK
	if(m_PendingRevisionBroadcast)
	{
		bool AnyBusy = false;
		for(const auto &State : m_aKinds)
		{
			if(!IsKindEnabled(State.m_Kind))
				continue;
			if(State.m_Kind != EAssetKind::GAME && !HasOtherDOClientPlayers)
				continue;
			if(State.m_pUploadRequest || State.m_pHeartbeatRequest || State.m_pDummyHeartbeatRequest || !State.m_PendingDummyName.empty() || State.m_NeedsHeartbeatSync || State.m_NextHeartbeatTime == 0) // src_do
				AnyBusy = true;
		}
		if(!AnyBusy)
		{
			m_LocalRevision = (m_LocalRevision + 1) & 0x3u;
			m_PendingRevisionBroadcast = false;
			m_InfoRetriesLeft = 3; // src_do: retry if DDNet server rate-limits CL_CHANGEINFO
			m_NextInfoRetryTime = Now + Freq * 3;
			GameClient()->SendInfo(false);
			if(GameClient()->Client()->DummyConnected())
				GameClient()->SendDummyInfo(false);
		}
	}
	else if(m_InfoRetriesLeft > 0 && Now >= m_NextInfoRetryTime) // src_do
	{
		bool NeedRetry = false;
		const int MainId = GameClient()->m_aLocalIds[0];
		if(MainId >= 0 && MainId < MAX_CLIENTS && (((unsigned int)GameClient()->m_aClients[MainId].m_ColorFeet) & 0x3u) != m_LocalRevision)
			NeedRetry = true;
		if(GameClient()->Client()->DummyConnected())
		{
			const int DummyId = GameClient()->m_aLocalIds[1];
			if(DummyId >= 0 && DummyId < MAX_CLIENTS && (((unsigned int)GameClient()->m_aClients[DummyId].m_ColorFeet) & 0x3u) != m_LocalRevision)
				NeedRetry = true;
		}
		if(NeedRetry)
		{
			--m_InfoRetriesLeft;
			m_NextInfoRetryTime = Now + Freq * 3;
			GameClient()->SendInfo(false);
			if(GameClient()->Client()->DummyConnected())
				GameClient()->SendDummyInfo(false);
		}
		else
		{
			m_InfoRetriesLeft = 0;
		}
	}
} // src_do
