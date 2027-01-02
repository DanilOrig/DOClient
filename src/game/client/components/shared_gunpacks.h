#ifndef GAME_CLIENT_COMPONENTS_SHARED_GUNPACKS_H
#define GAME_CLIENT_COMPONENTS_SHARED_GUNPACKS_H

#include <engine/graphics.h>
#include <engine/http.h>
#include <engine/image.h>
#include <game/client/component.h>
#include <generated/protocol.h>

#include <condition_variable>
#include <cstdint>
#include <ctime>
#include <deque>
#include <memory>
#include <mutex>
#include <string>
#include <thread>
#include <unordered_map>
#include <unordered_set>
#include <vector>

class CSharedGunpacks : public CComponent
{
public:
	enum class EAssetKind
	{
		GAME = 0,
		EMOTICONS,
		PARTICLES,
		NUM_KINDS
	};

	struct SPackEntry
	{
		EAssetKind m_Kind = EAssetKind::GAME;
		bool m_Loaded = false;
		bool m_Failed = false;
		mutable int64_t m_LastUsedTime = 0; // src_do
		int64_t m_RetryAfterTime = 0;

		// game.png sprites
		IGraphics::CTextureHandle m_aSpriteWeapons[NUM_WEAPONS];
		IGraphics::CTextureHandle m_aSpriteWeaponProjectiles[NUM_WEAPONS]; // src_do
		IGraphics::CTextureHandle m_aaSpriteWeaponsMuzzles[NUM_WEAPONS][3];
		IGraphics::CTextureHandle m_SpriteHookHead;
		IGraphics::CTextureHandle m_SpriteHookChain;

		// emoticons.png sprites
		IGraphics::CTextureHandle m_aSpriteEmoticons[16];

		// particles.png sprites
		IGraphics::CTextureHandle m_aSpriteParticles[10];
	};

	int Sizeof() const override { return sizeof(*this); } // src_do
	void OnInit() override;
	void OnShutdown() override;
	void OnReset() override;
	void OnRender() override;

	IGraphics::CTextureHandle WeaponTexture(int ClientId, int Weapon) const;
	IGraphics::CTextureHandle ProjectileTexture(int ClientId, int Weapon) const; // src_do
	IGraphics::CTextureHandle MuzzleTexture(int ClientId, int Weapon, int Index) const;
	IGraphics::CTextureHandle HookHeadTexture(int ClientId) const;
	IGraphics::CTextureHandle HookChainTexture(int ClientId) const;
	IGraphics::CTextureHandle EmoticonTexture(int ClientId, int EmoticonIndex) const;
	IGraphics::CTextureHandle ParticleTexture(int ClientId, int ParticleIndex) const;

	void ForceSync();
	void ClearCache();
	void StatusText(char *pBuf, size_t BufSize) const;
	uint32_t LocalRevision() const { return m_LocalRevision; } // src_do

private:
	struct SDownloadJob
	{
		std::string m_Hash;
		EAssetKind m_Kind = EAssetKind::GAME;
		std::shared_ptr<IHttpRequest> m_pRequest;
	};

	struct SDecodeJob
	{
		std::string m_CacheKey;
		std::string m_Hash;
		std::string m_DiskPath;
		EAssetKind m_Kind = EAssetKind::GAME;
		std::vector<uint8_t> m_RawData;
		bool m_SaveToDisk = false;
	};

	struct SReadyPack
	{
		std::string m_CacheKey;
		std::string m_Hash;
		EAssetKind m_Kind = EAssetKind::GAME;
		CImageInfo m_Image;
		bool m_Ok = false;
	};

	struct SKindState
	{
		EAssetKind m_Kind = EAssetKind::GAME;
		std::unordered_map<std::string, std::string> m_PlayerHashes;
		mutable std::unordered_map<std::string, std::string> m_LastLoadedPlayerHashes; // src_do
		std::shared_ptr<IHttpRequest> m_pUploadRequest;
		std::shared_ptr<IHttpRequest> m_pHeartbeatRequest;
		std::shared_ptr<IHttpRequest> m_pDummyHeartbeatRequest; // src_do
		std::shared_ptr<IHttpRequest> m_pPlayersRequest;
		std::string m_PendingUploadHash;
		std::string m_LocalAssetName;
		std::string m_LocalHash;
		std::string m_LastLocalName;
		std::string m_LastDummyName; // src_do
		std::string m_PendingDummyName; // src_do
		std::string m_PendingDummyHash; // src_do
		time_t m_LocalFileTime = 0;
		uint64_t m_LocalFileSize = 0;
		int64_t m_NextHeartbeatTime = 0;
		int64_t m_NextPollTime = 0;
		int64_t m_NextLocalCheckTime = 0;
		int64_t m_NextUploadRetryTime = 0;
		bool m_NeedsHeartbeatSync = false; // src_do
	};

	static constexpr size_t MAX_PACK_BYTES = 4 * 1024 * 1024;
	static constexpr const char *CACHE_DIR = "shared_gunpacks";
	static constexpr size_t MAX_LOADED_PACKS = 40; // src_do
	static constexpr const char *UPLOADED_LIST_FILE = "uploaded_hashes.txt"; // src_do
	static constexpr const char *API_URL = "https://d5d9hs2bd6gcsd2mlmud.c9rejyzt.apigw.yandexcloud.net";

	SKindState m_aKinds[static_cast<int>(EAssetKind::NUM_KINDS)];
	std::unordered_map<std::string, SPackEntry> m_Packs;
	std::unordered_map<std::string, SDownloadJob> m_Downloads;
	std::unordered_set<std::string> m_UploadedHashes;

	std::string m_LastServerAddr;
	std::string m_LastError;
	uint32_t m_LocalRevision = 0; // src_do
	bool m_PendingRevisionBroadcast = false; // src_do
	int64_t m_NextInfoRetryTime = 0; // src_do
	int m_InfoRetriesLeft = 0; // src_do
	std::unordered_map<int, uint32_t> m_SeenClientRevisions; // src_do

	std::thread m_WorkerThread;
	std::mutex m_WorkerMutex;
	std::condition_variable m_WorkerCv;
	std::deque<SDecodeJob> m_DecodeQueue;
	std::deque<SReadyPack> m_ReadyQueue;
	std::unordered_set<std::string> m_PendingDecodeKeys;
	bool m_WorkerStop = false;
	bool m_NeedsTrimCache = false;

	bool IsKindEnabled(EAssetKind Kind) const;
	const char *KindAssetConfig(EAssetKind Kind) const;
	const char *KindDirectory(EAssetKind Kind) const;
	const char *KindFilename(EAssetKind Kind) const;
	std::string KindServerKey(EAssetKind Kind, const std::string &ServerAddr) const;
	std::string PackCacheKey(EAssetKind Kind, const std::string &Hash) const;

	bool IsValidHash(const char *pHash) const;
	bool IsDefaultToken(const char *pHash) const; // src_do
	std::string CurrentServerAddress() const;
	const char *LocalPlayerName() const;
	const char *DummyPlayerName() const; // src_do
	const SPackEntry *FindPackForClient(int ClientId, EAssetKind Kind) const;

	bool UploadPackImage(SPackEntry &Entry, EAssetKind Kind, CImageInfo &ImgInfo);
	void EnqueueDecodeJob(SDecodeJob &&Job);
	void ProcessReadyPacks();
	void WorkerLoop();
	void StartWorker();
	void StopWorker();
	bool TryQueuePackFromDisk(EAssetKind Kind, const std::string &Hash);
	std::string CacheFileFullPath(const std::string &Hash) const;
	void UnloadPack(SPackEntry &Entry);
	void UnloadAllPacks();
	void TrimCacheIfNeeded();
	void EvictUnusedPacksIfNeeded(); // src_do
	void LoadUploadedHashes(); // src_do
	void SaveUploadedHashes(); // src_do

	void RefreshLocalPack(SKindState &State);
	void StartUploadIfNeeded(SKindState &State, const uint8_t *pData, size_t DataSize, const std::string &Hash);
	void SendHeartbeat(SKindState &State);
	void PollPlayers(SKindState &State);
	void StartDownload(EAssetKind Kind, const std::string &Hash);
	void ProcessRequests();
	void AbortAllRequests();
};

#endif
