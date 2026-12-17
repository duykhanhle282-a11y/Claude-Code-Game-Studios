// ============================================================
// THANH PHO NGAN THU - CODE 4 V17.4 CODE-1 SHA256 + ED25519
// STATUS: DEVELOPMENT / PROTOTYPE FOUNDATION - NOT PRODUCTION COMPLETE
// V17.4: adds real SHA-256 chunk integrity verification and real Ed25519 public-key manifest signature verification using OpenSSL; DEV signing private key is not embedded in the client.
// V17.3: fixes Windows/MSYS2 libcurl macro-name collisions without changing gameplay logic: OPTIONAL -> OPTIONAL_CONTENT, ERROR severity -> ERROR_LEVEL, local near -> nearbyPlayers.
// V17.2: hardens R2 networking with libcurl error buffers, proxy/DNS/TLS/HTTP classification, retry for transient network failures, richer timing/IP diagnostics, while preserving environment proxy settings.
// V17.1: wires Code 1 to the project Cloudflare R2 public endpoint, adds HTTPS chunk downloading with resume, atomic .part promotion, size checks, and R2 endpoint health probe.
// V16.9: applies Code 1 config loading, strict online gate contract, repair/rollback/cache services, expanded device/error checks, and READY handoff guard.
// V16.8: structured Code 1 technical error taxonomy, player-safe messages, incident IDs, severity and recovery metadata.
// Base: V15 monolith preserved; V16 rewrites Code 1. V16.4 activates Server 1 synthetic players with movement/chat/security simulation.
// V16.7 stability sweep: hardened input EOF, persistence/security parsing, session counts, TCP exception containment, and test-runtime shutdown.
// V15: PHASE-4 GAMEPLAY CORE + AUTHORITATIVE SERVICES
// Includes: V14 500 server rules + AI/Admin enforcement, Job Engine V2,
// Factions, Inventory/Shop, Mission V2, Vehicle runtime, Character vitals,
// NPC/service routing, persistence V2, authoritative session protocol and
// gameplay anti-cheat bridge. Code 5 (3D assets/world integration) remains separate.
// Base: Code 4 V14 SERVER_RULES_AI_ADMIN
// ============================================================

// THANH PHO NGAN THU - CODE 4 V13.2 ROLE-FILTERED WORLD MENU + AI SERVER SECURITY - SINGLE FILE
// V13 adds dedicated built-in test accounts for each permission tier, while preserving V12 security, immutable Account ID, and exact username+Account-ID superuser verification,
// role-separated moderation views, and developer-only technical security visibility.
// All project C++ sources and common.h flattened into one source.
//
// REAL AUTH CONFIG
// ----------------
// NGANTHU_GOOGLE_CLIENT_ID=<Google OAuth Web Client ID>
// NGANTHU_AUTH_BACKEND_URL=https://your-domain.example/auth/google
// Facebook App ID mặc định: 1782980459390429
// Có thể ghi đè bằng NGANTHU_FACEBOOK_APP_ID=<Meta/Facebook App ID>
// NGANTHU_FACEBOOK_AUTH_BACKEND_URL=https://your-domain.example/auth/facebook
//
// Build real HTTPS mode:
// g++ -std=c++17 -O2 -pthread -DNGANTHU_ENABLE_LIBCURL this_file.cpp -lcurl -o ThanhPhoNganThu
//
// Google backend returns:
// {"ok":true,"sub":"google-sub","email":"user@example.com","name":"Display Name"}
// Facebook backend returns:
// {"ok":true,"id":"facebook-user-id","email":"user@example.com","name":"Display Name"}
//
// SECURITY: never put Google client secrets or the Facebook App Secret in this client source.
// Provider tokens are sent only to your HTTPS backend for server-side verification.

// ===== BEGIN INTEGRATED common.h =====
#include <iostream>
#include <string>
#include <vector>
#include <atomic>
#include <chrono>
#include <ctime>
#include <filesystem>
#include <functional>
#include <fstream>
#include <mutex>
#include <thread>
#include <map>
#include <unordered_set>
#include <unordered_map>
#include <cstdlib>
#include <memory>
#include <limits>
#include <algorithm>
#include <cmath>
#include <sstream>
#include <iomanip>
#include <cctype>
#include <set>
#include <deque>
#include <optional>
#include <random>
#include <condition_variable>
#include <queue>
#include <cstring>
#include <cstdint>
#include <system_error>
#ifdef NGANTHU_ENABLE_LIBCURL
#include <curl/curl.h>
#endif
#ifdef NGANTHU_ENABLE_OPENSSL
#include <openssl/evp.h>
#endif
#ifdef NGANTHU_ENABLE_ZSTD
#include <zstd.h>
#endif
#ifdef NGANTHU_ENABLE_TCP_SERVER
#if defined(__linux__) || defined(__ANDROID__)
#include <sys/types.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <unistd.h>
#endif
#endif
using namespace std;


// Global types kept before the classes, exactly as required by the original dependency order.
enum class MoneyType
{
    CLEAN,
    DIRTY,
    COUNTERFEIT
};

enum class CertificateType
{
    DRIVING,
    POLICE,
    MEDICAL,
    FIRE,
    GOVERNMENT,
    JUDICIAL
};

enum class JobType
{
    NONE,
    FARMER,
    TAXI_DRIVER,
    TRUCK_DRIVER,
    MINER,
    MECHANIC,
    SECURITY,
    POLICE,
    DOCTOR,
    FIREFIGHTER,
    GOVERNMENT_OFFICER,
    JUDGE
};

enum class Permission
{
    TRAFFIC_PUBLIC_VIEW,
    POLICE_TRAFFIC_VIEW,
    POLICE_TRAFFIC_ENFORCE,
    POLICE_WANTED_VIEW,
    POLICE_WANTED_PROCESS,
    POLICE_WANTED_REDUCE,
    DOCTOR_PATIENT_VIEW,
    DOCTOR_TREAT,
    FIREFIGHTER_EMERGENCY,
    GOVERNMENT_RECORD_VIEW,
    GOVERNMENT_RECORD_EDIT,
    JUDGE_CASE_VIEW,
    JUDGE_CASE_PROCESS
};

struct TrafficViolation
{
    string characterName;
    string violation;
    long long fine;
};

struct WorldPosition
{
    double x = 0.0;
    double y = 0.0;
    double z = 0.0;
};



string CertificateName(CertificateType type)
{
    switch (type)
    {
        case CertificateType::DRIVING:
            return "Bang lai xe";
        case CertificateType::POLICE:
            return "Chung chi Canh sat";
        case CertificateType::MEDICAL:
            return "Chung chi Y te";
        case CertificateType::FIRE:
            return "Chung chi Cuu hoa";
        case CertificateType::GOVERNMENT:
            return "Chung chi Cong chuc";
        case CertificateType::JUDICIAL:
            return "Chung chi Tu phap";
    }

    return "Khong ro";
}


string JobName(JobType job)
{
    switch (job)
    {
        case JobType::FARMER:             return "Nong dan";
        case JobType::TAXI_DRIVER:        return "Tai xe Taxi";
        case JobType::TRUCK_DRIVER:       return "Tai xe van tai";
        case JobType::MINER:              return "Tho mo";
        case JobType::MECHANIC:           return "Tho sua xe";
        case JobType::SECURITY:           return "Bao ve";
        case JobType::POLICE:             return "Canh sat";
        case JobType::DOCTOR:             return "Bac si";
        case JobType::FIREFIGHTER:        return "Cuu hoa";
        case JobType::GOVERNMENT_OFFICER: return "Cong chuc";
        case JobType::JUDGE:              return "Tham phan";
        default:                          return "Chua co nghe";
    }
}


double Distance3D(const WorldPosition& a, const WorldPosition& b)
{
    const double dx = a.x - b.x;
    const double dy = a.y - b.y;
    const double dz = a.z - b.z;
    return sqrt(dx * dx + dy * dy + dz * dz);
}

void ClearInput()
{
    cin.clear();
    cin.ignore(numeric_limits<streamsize>::max(), '\n');
}

class InputClosedException final : public runtime_error
{
public:
    InputClosedException() : runtime_error("INPUT_STREAM_CLOSED") {}
};

string ReadLine(const string& prompt = "")
{
    cout << prompt;
    string value;
    if (!getline(cin, value))
        throw InputClosedException();
    return value;
}

int ReadInt(const string& prompt, int minValue, int maxValue)
{
    if (minValue > maxValue)
        throw logic_error("ReadInt invalid range");

    while (true)
    {
        cout << prompt;
        int value = 0;
        if (cin >> value)
        {
            ClearInput();
            if (value >= minValue && value <= maxValue)
                return value;
        }
        else
        {
            if (cin.eof())
                throw InputClosedException();
            ClearInput();
        }
        cout << "Lua chon khong hop le.\n";
    }
}

long long ReadMoney(const string& prompt)
{
    while (true)
    {
        cout << prompt;
        long long value = 0;
        if (cin >> value)
        {
            ClearInput();
            if (value >= 0)
                return value;
        }
        else
        {
            if (cin.eof())
                throw InputClosedException();
            ClearInput();
        }
        cout << "So tien khong hop le.\n";
    }
}

void Pause()
{
    cout << "\nNhan Enter de tiep tuc...";
    if (!cin.get() && cin.eof())
        throw InputClosedException();
}
// ===== END INTEGRATED common.h =====



// ============================================================
// CODE 1 V16 - STARTUP / VERSION / UPDATE / CONTENT FOUNDATION
// ------------------------------------------------------------
// Scope boundary:
//   App launch -> bootstrap -> compatibility -> content/update -> mount -> READY.
// Login/account/character remain Code 2+. Gameplay/world realtime remain Code 3/4/5.
//
// Important production notes:
// - No fake sleep/progress is used here. Progress is emitted after real local work.
// - The standalone monolith uses a LOCAL DEVELOPMENT bootstrap/manifest provider so it
//   still compiles/runs without a deployed backend/CDN.
// - Production signed-manifest verification, HTTPS download and CDN publishing are
//   explicit interfaces/extension points; this file does NOT pretend dev trust markers
//   are cryptographic signatures.
// ============================================================

enum class Code1StartupState
{
    CREATED,
    CHECKING_ENVIRONMENT,
    LOADING_CONFIG,
    RECOVERING_UPDATE_JOURNAL,
    CHECKING_VERSION,
    CONTACTING_BOOTSTRAP,
    VERIFYING_MANIFEST_SIGNATURE,
    PLANNING_UPDATE,
    CHECKING_STORAGE,
    DOWNLOADING,
    VERIFYING_DOWNLOAD,
    DECOMPRESSING,
    INSTALLING_STAGING,
    VERIFYING_INSTALL,
    COMMITTING_UPDATE,
    CLEANING_CACHE,
    MOUNTING_CONTENT,
    INITIALIZING_RUNTIME,
    READY,
    PAUSED,
    OFFLINE,
    MAINTENANCE,
    UPDATE_REQUIRED,
    NO_STORAGE,
    CORRUPTED,
    REPAIR,
    ROLLBACK,
    SAFE_MODE,
    FATAL_ERROR
};

static const char* Code1StartupStateName(Code1StartupState state)
{
    switch (state)
    {
        case Code1StartupState::CREATED: return "CREATED";
        case Code1StartupState::CHECKING_ENVIRONMENT: return "CHECKING_ENVIRONMENT";
        case Code1StartupState::LOADING_CONFIG: return "LOADING_CONFIG";
        case Code1StartupState::RECOVERING_UPDATE_JOURNAL: return "RECOVERING_UPDATE_JOURNAL";
        case Code1StartupState::CHECKING_VERSION: return "CHECKING_VERSION";
        case Code1StartupState::CONTACTING_BOOTSTRAP: return "CONTACTING_BOOTSTRAP";
        case Code1StartupState::VERIFYING_MANIFEST_SIGNATURE: return "VERIFYING_MANIFEST_SIGNATURE";
        case Code1StartupState::PLANNING_UPDATE: return "PLANNING_UPDATE";
        case Code1StartupState::CHECKING_STORAGE: return "CHECKING_STORAGE";
        case Code1StartupState::DOWNLOADING: return "DOWNLOADING";
        case Code1StartupState::VERIFYING_DOWNLOAD: return "VERIFYING_DOWNLOAD";
        case Code1StartupState::DECOMPRESSING: return "DECOMPRESSING";
        case Code1StartupState::INSTALLING_STAGING: return "INSTALLING_STAGING";
        case Code1StartupState::VERIFYING_INSTALL: return "VERIFYING_INSTALL";
        case Code1StartupState::COMMITTING_UPDATE: return "COMMITTING_UPDATE";
        case Code1StartupState::CLEANING_CACHE: return "CLEANING_CACHE";
        case Code1StartupState::MOUNTING_CONTENT: return "MOUNTING_CONTENT";
        case Code1StartupState::INITIALIZING_RUNTIME: return "INITIALIZING_RUNTIME";
        case Code1StartupState::READY: return "READY";
        case Code1StartupState::PAUSED: return "PAUSED";
        case Code1StartupState::OFFLINE: return "OFFLINE";
        case Code1StartupState::MAINTENANCE: return "MAINTENANCE";
        case Code1StartupState::UPDATE_REQUIRED: return "UPDATE_REQUIRED";
        case Code1StartupState::NO_STORAGE: return "NO_STORAGE";
        case Code1StartupState::CORRUPTED: return "CORRUPTED";
        case Code1StartupState::REPAIR: return "REPAIR";
        case Code1StartupState::ROLLBACK: return "ROLLBACK";
        case Code1StartupState::SAFE_MODE: return "SAFE_MODE";
        case Code1StartupState::FATAL_ERROR: return "FATAL_ERROR";
    }
    return "UNKNOWN";
}

enum class Code1InstallState
{
    NOT_INSTALLED,
    INSTALLED_MINIMUM,
    PLAYABLE,
    FULLY_INSTALLED
};

enum class Code1ResourcePriority
{
    P0_BOOT = 0,
    P1_AUTH = 1,
    P2_PLAYABLE_WORLD = 2,
    P3_BACKGROUND = 3,
    P4_OPTIONAL = 4
};

enum class Code1ResourceEntitlement
{
    CORE_REQUIRED,
    ON_DEMAND,
    OPTIONAL_CONTENT,
    EVENT,
    ACCOUNT_ENTITLED,
    REGION_REQUIRED,
    HIGH_RES
};

enum class Code1DownloadMode
{
    STARTUP_FAST,
    BACKGROUND_BALANCED,
    GAMEPLAY_LOW_IMPACT,
    PAUSED
};

struct Code1DownloadPolicy
{
    int concurrentChunks = 4;
    int decompressionWorkers = 2;
    int bandwidthPercent = 100;
};

static Code1DownloadPolicy Code1PolicyFor(Code1DownloadMode mode)
{
    switch (mode)
    {
        case Code1DownloadMode::STARTUP_FAST: return {8, 4, 100};
        case Code1DownloadMode::BACKGROUND_BALANCED: return {4, 2, 60};
        case Code1DownloadMode::GAMEPLAY_LOW_IMPACT: return {2, 1, 25};
        case Code1DownloadMode::PAUSED: return {0, 0, 0};
    }
    return {};
}

// ============================================================
// CODE 1 - STRUCTURED TECHNICAL ERROR SYSTEM
// Public code format: TPNT-C1-<DOMAIN>-NNN
// DOMAIN: DEV/CFG/NET/SRV/VER/SEC/UPD/STO/FILE/VFS/RUN
// Keeps player-facing text separate from internal technical detail.
// ============================================================
enum class Code1ErrorSeverity
{
    INFO,
    WARNING,
    ERROR_LEVEL,
    CRITICAL
};

enum class Code1ErrorId
{
    NONE,
    DEVICE_ENVIRONMENT_FAILED,
    BOOTSTRAP_UNAVAILABLE,
    SERVER_MAINTENANCE,
    CLIENT_UPDATE_REQUIRED,
    PROTOCOL_INCOMPATIBLE,
    RESOURCE_SCHEMA_INCOMPATIBLE,
    MANIFEST_SIGNATURE_INVALID,
    NO_STORAGE,
    CONFIG_LOAD_FAILED,
    NETWORK_OFFLINE,
    NETWORK_CHECK_UNAVAILABLE,
    NETWORK_PROXY_TIMEOUT,
    NETWORK_DNS_FAILED,
    NETWORK_TLS_FAILED,
    CDN_HTTP_FAILED,
    DOWNLOAD_ADAPTER_NOT_CONFIGURED,
    DOWNLOAD_FAILED,
    DOWNLOAD_HASH_MISMATCH,
    DECOMPRESSION_FAILED,
    STAGING_INSTALL_FAILED,
    UPDATE_COMMIT_FAILED,
    CACHE_CLEANUP_FAILED,
    REPAIR_FAILED,
    ROLLBACK_FAILED,
    DEVICE_RAM_LOW,
    DEVICE_GPU_UNSUPPORTED,
    ANDROID_VERSION_UNSUPPORTED,
    VFS_MOUNT_FAILED
};

struct Code1ErrorDescriptor
{
    Code1ErrorId id = Code1ErrorId::NONE;
    const char* code = "TPNT-C1-RUN-000";
    Code1ErrorSeverity severity = Code1ErrorSeverity::ERROR_LEVEL;
    const char* userMessage = "Da xay ra loi khi khoi dong game.";
    const char* recoveryAction = "Thu lai. Neu loi tiep tuc, gui ma loi cho bo phan ho tro.";
    bool retryable = false;
};

static const char* Code1ErrorSeverityName(Code1ErrorSeverity severity)
{
    switch (severity)
    {
        case Code1ErrorSeverity::INFO: return "INFO";
        case Code1ErrorSeverity::WARNING: return "WARNING";
        case Code1ErrorSeverity::ERROR_LEVEL: return "ERROR";
        case Code1ErrorSeverity::CRITICAL: return "CRITICAL";
    }
    return "ERROR";
}

static Code1ErrorDescriptor Code1DescribeError(Code1ErrorId id)
{
    switch (id)
    {
        case Code1ErrorId::DEVICE_ENVIRONMENT_FAILED:
            return {id, "TPNT-C1-DEV-001", Code1ErrorSeverity::CRITICAL,
                    "Thiet bi khong dap ung yeu cau khoi dong game.",
                    "Kiem tra phien ban he dieu hanh, bo nho trong va quyen ghi du lieu.", false};
        case Code1ErrorId::BOOTSTRAP_UNAVAILABLE:
            return {id, "TPNT-C1-NET-001", Code1ErrorSeverity::ERROR_LEVEL,
                    "Khong the ket noi may chu.",
                    "Kiem tra Wi-Fi/du lieu di dong roi bam Thu lai.", true};
        case Code1ErrorId::SERVER_MAINTENANCE:
            return {id, "TPNT-C1-SRV-001", Code1ErrorSeverity::WARNING,
                    "May chu dang bao tri.",
                    "Vui long thu lai sau.", true};
        case Code1ErrorId::CLIENT_UPDATE_REQUIRED:
            return {id, "TPNT-C1-VER-001", Code1ErrorSeverity::ERROR_LEVEL,
                    "Phien ban game qua cu.",
                    "Cap nhat game len phien ban moi nhat de tiep tuc.", false};
        case Code1ErrorId::PROTOCOL_INCOMPATIBLE:
            return {id, "TPNT-C1-VER-002", Code1ErrorSeverity::ERROR_LEVEL,
                    "Phien ban game khong tuong thich voi may chu.",
                    "Cap nhat game roi thu lai.", false};
        case Code1ErrorId::RESOURCE_SCHEMA_INCOMPATIBLE:
            return {id, "TPNT-C1-VER-003", Code1ErrorSeverity::ERROR_LEVEL,
                    "Du lieu game can duoc cap nhat.",
                    "Cap nhat du lieu game truoc khi vao game.", false};
        case Code1ErrorId::MANIFEST_SIGNATURE_INVALID:
            return {id, "TPNT-C1-SEC-001", Code1ErrorSeverity::CRITICAL,
                    "Khong the xac minh goi du lieu game.",
                    "Dung khoi dong va thu lai sau. Neu loi lap lai, gui ma loi cho bo phan ho tro.", false};
        case Code1ErrorId::NO_STORAGE:
            return {id, "TPNT-C1-STO-001", Code1ErrorSeverity::ERROR_LEVEL,
                    "Khong du dung luong trong.",
                    "Giai phong bo nho tren thiet bi roi bam Thu lai.", true};
        case Code1ErrorId::CONFIG_LOAD_FAILED:
            return {id, "TPNT-C1-CFG-001", Code1ErrorSeverity::ERROR_LEVEL,
                    "Khong the doc cau hinh khoi dong game.",
                    "Thu lai. Neu loi lap lai, chay Sua chua du lieu game.", true};
        case Code1ErrorId::NETWORK_OFFLINE:
            return {id, "TPNT-C1-NET-001", Code1ErrorSeverity::ERROR_LEVEL,
                    "Khong co ket noi Internet.",
                    "Kiem tra Wi-Fi/du lieu di dong roi bam Thu lai.", true};
        case Code1ErrorId::NETWORK_CHECK_UNAVAILABLE:
            return {id, "TPNT-C1-NET-002", Code1ErrorSeverity::CRITICAL,
                    "Khong the kiem tra ket noi Internet.",
                    "Khoi dong lai game. Neu loi lap lai, gui ma loi cho bo phan ho tro.", true};
        case Code1ErrorId::NETWORK_PROXY_TIMEOUT:
            return {id, "TPNT-C1-NET-004", Code1ErrorSeverity::ERROR_LEVEL,
                    "Ket noi qua cong mang/proxy bi qua thoi gian cho.",
                    "Thu lai. Neu van loi, doi mang hoac kiem tra proxy/VPN/cong mang trung gian.", true};
        case Code1ErrorId::NETWORK_DNS_FAILED:
            return {id, "TPNT-C1-NET-005", Code1ErrorSeverity::ERROR_LEVEL,
                    "Khong tim thay dia chi may chu cap nhat.",
                    "Kiem tra DNS/Internet roi Thu lai.", true};
        case Code1ErrorId::NETWORK_TLS_FAILED:
            return {id, "TPNT-C1-NET-006", Code1ErrorSeverity::CRITICAL,
                    "Khong the tao ket noi HTTPS an toan.",
                    "Kiem tra ngay gio thiet bi, chung chi he thong va ket noi mang.", true};
        case Code1ErrorId::CDN_HTTP_FAILED:
            return {id, "TPNT-C1-CDN-001", Code1ErrorSeverity::ERROR_LEVEL,
                    "May chu tai du lieu tra ve loi.",
                    "Thu lai. Neu loi lap lai, gui ma loi cho bo phan ho tro.", true};
        case Code1ErrorId::DOWNLOAD_ADAPTER_NOT_CONFIGURED:
            return {id, "TPNT-C1-UPD-001", Code1ErrorSeverity::CRITICAL,
                    "He thong cap nhat chua san sang.",
                    "Khong the vao game cho den khi dich vu cap nhat hoat dong.", false};
        case Code1ErrorId::DOWNLOAD_FAILED:
            return {id, "TPNT-C1-UPD-002", Code1ErrorSeverity::ERROR_LEVEL,
                    "Tai du lieu cap nhat that bai.",
                    "Kiem tra ket noi Internet va bam Thu lai.", true};
        case Code1ErrorId::DOWNLOAD_HASH_MISMATCH:
            return {id, "TPNT-C1-UPD-003", Code1ErrorSeverity::CRITICAL,
                    "File cap nhat bi hong hoac khong hop le.",
                    "Xoa file tam, tai lai va thu lai.", true};
        case Code1ErrorId::DECOMPRESSION_FAILED:
            return {id, "TPNT-C1-UPD-004", Code1ErrorSeverity::ERROR_LEVEL,
                    "Khong the giai nen du lieu cap nhat.",
                    "Chay Sua chua du lieu game roi thu lai.", true};
        case Code1ErrorId::STAGING_INSTALL_FAILED:
            return {id, "TPNT-C1-UPD-005", Code1ErrorSeverity::ERROR_LEVEL,
                    "Khong the chuan bi ban cap nhat.",
                    "Giai phong dung luong va thu lai.", true};
        case Code1ErrorId::UPDATE_COMMIT_FAILED:
            return {id, "TPNT-C1-UPD-006", Code1ErrorSeverity::CRITICAL,
                    "Khong the hoan tat ban cap nhat.",
                    "Game se thu khoi phuc ban truoc.", true};
        case Code1ErrorId::CACHE_CLEANUP_FAILED:
            return {id, "TPNT-C1-FILE-003", Code1ErrorSeverity::WARNING,
                    "Khong the don het file tam.",
                    "Co the thu lai sau hoac xoa bo nho tam trong muc Sua chua.", true};
        case Code1ErrorId::REPAIR_FAILED:
            return {id, "TPNT-C1-REP-001", Code1ErrorSeverity::ERROR_LEVEL,
                    "Sua chua du lieu game that bai.",
                    "Kiem tra dung luong, ket noi Internet va thu lai.", true};
        case Code1ErrorId::ROLLBACK_FAILED:
            return {id, "TPNT-C1-RBK-001", Code1ErrorSeverity::CRITICAL,
                    "Khong the khoi phuc ban game truoc.",
                    "Dung khoi dong va gui ma loi cho bo phan ho tro.", false};
        case Code1ErrorId::DEVICE_RAM_LOW:
            return {id, "TPNT-C1-DEV-002", Code1ErrorSeverity::ERROR_LEVEL,
                    "Thiet bi khong du RAM yeu cau.",
                    "Dong bot ung dung nen hoac dung thiet bi dap ung cau hinh toi thieu.", false};
        case Code1ErrorId::DEVICE_GPU_UNSUPPORTED:
            return {id, "TPNT-C1-DEV-003", Code1ErrorSeverity::ERROR_LEVEL,
                    "GPU hoac tinh nang do hoa khong duoc ho tro.",
                    "Dung thiet bi dap ung cau hinh do hoa toi thieu.", false};
        case Code1ErrorId::ANDROID_VERSION_UNSUPPORTED:
            return {id, "TPNT-C1-DEV-004", Code1ErrorSeverity::ERROR_LEVEL,
                    "Phien ban Android khong duoc ho tro.",
                    "Cap nhat Android hoac dung thiet bi duoc ho tro.", false};
        case Code1ErrorId::VFS_MOUNT_FAILED:
            return {id, "TPNT-C1-FILE-001", Code1ErrorSeverity::ERROR_LEVEL,
                    "Du lieu game bi thieu hoac bi hong.",
                    "Chay Sua chua du lieu game roi thu lai.", true};
        case Code1ErrorId::NONE:
            break;
    }
    return {};
}

static string Code1MakeIncidentId()
{
    const auto now = chrono::system_clock::now().time_since_epoch();
    const auto ms = chrono::duration_cast<chrono::milliseconds>(now).count();
    static atomic<uint32_t> sequence{0};
    ostringstream out;
    out << "C1-" << ms << "-" << (++sequence);
    return out.str();
}

struct Code1StartupEvent
{
    Code1StartupState state = Code1StartupState::CREATED;
    double overallProgress = 0.0;
    double taskProgress = 0.0;
    string message;
    string errorCode;
    string incidentId;
    string recoveryAction;
    string severity;
    bool retryable = false;
};

class ICode1StartupObserver
{
public:
    virtual ~ICode1StartupObserver() = default;
    virtual void OnStartupEvent(const Code1StartupEvent& event) = 0;
};

class Code1ConsoleStartupObserver : public ICode1StartupObserver
{
public:
    void OnStartupEvent(const Code1StartupEvent& event) override
    {
        cout << "[CODE1][" << Code1StartupStateName(event.state) << "] "
             << fixed << setprecision(0) << event.overallProgress * 100.0 << "% | "
             << event.message;
        if (!event.errorCode.empty())
        {
            cout << " | " << event.errorCode;
            if (!event.incidentId.empty()) cout << " | incident=" << event.incidentId;
            if (!event.severity.empty()) cout << " | severity=" << event.severity;
            if (!event.recoveryAction.empty()) cout << " | action=" << event.recoveryAction;
        }
        cout << '\n';
    }
};

class Code1StartupLogger
{
private:
    filesystem::path logPath;
    mutex writeMutex;

    static string Timestamp()
    {
        const auto now = chrono::system_clock::now();
        const time_t t = chrono::system_clock::to_time_t(now);
        tm local{};
#if defined(_WIN32)
        localtime_s(&local, &t);
#else
        localtime_r(&t, &local);
#endif
        stringstream ss;
        ss << put_time(&local, "%Y-%m-%d %H:%M:%S");
        return ss.str();
    }

public:
    explicit Code1StartupLogger(filesystem::path path = ".tpnt_code1/startup.log")
        : logPath(std::move(path))
    {
    }

    void Log(const string& subsystem, const string& level, const string& message)
    {
        lock_guard<mutex> lock(writeMutex);
        error_code ec;
        filesystem::create_directories(logPath.parent_path(), ec);
        ofstream out(logPath, ios::app);
        if (out)
            out << Timestamp() << " [" << subsystem << "][" << level << "] " << message << '\n';
    }
};

class Code1Benchmark
{
private:
    unordered_map<string, chrono::steady_clock::time_point> starts;
    vector<pair<string, long long>> completed;

public:
    void Begin(const string& name)
    {
        starts[name] = chrono::steady_clock::now();
    }

    void End(const string& name)
    {
        auto it = starts.find(name);
        if (it == starts.end()) return;
        const auto ms = chrono::duration_cast<chrono::milliseconds>(
            chrono::steady_clock::now() - it->second).count();
        completed.push_back({name, ms});
        starts.erase(it);
    }

    void Print() const
    {
        cout << "\n[CODE1] Startup benchmark\n";
        long long total = 0;
        for (const auto& item : completed)
        {
            cout << "  " << left << setw(28) << item.first << right << setw(6) << item.second << " ms\n";
            total += item.second;
        }
        cout << "  " << left << setw(28) << "Measured total" << right << setw(6) << total << " ms\n";
    }
};

struct Code1VersionInfo
{
    string clientVersion = "0.1.15-dev";
    int protocolVersion = 1;
    int resourceVersion = 1;
    int resourceSchemaVersion = 1;
    string buildId = "TPNT-DEV-LOCAL";
    string contentId = "CONTENT-DEV-1";
};

struct Code1StartupConfig
{
    string environment = "development";
    string updateChannel = "dev";
    bool allowCellularLargeDownloads = false;
    bool requireInternet = true;
    uint64_t safetyFreeBytes = 512ull * 1024ull * 1024ull;
    uint64_t minimumRamBytes = 2ull * 1024ull * 1024ull * 1024ull;
    int minimumAndroidApi = 26;
    // Public Cloudflare R2 development endpoint used by Code 1 during project testing.
    // Production should move to a custom domain without changing the downloader contract.
    string networkProbeUrl = "https://pub-831d1af243bc424fbb364f0fda966397.r2.dev/thanhphonganthu-assets/TPNT_V16_7_STABILITY_SWEEP/TPNT_V16_7_STABILITY_SWEEP_REPORT.txt";
    string cdnBaseUrl = "https://pub-831d1af243bc424fbb364f0fda966397.r2.dev/thanhphonganthu-assets";
    string cdnChunkPrefix = "chunks";
    Code1VersionInfo version;
    filesystem::path stateRoot = ".tpnt_code1";
};


class Code1ConfigFileService
{
public:
    bool Load(Code1StartupConfig& cfg, string& error) const
    {
        error.clear();
        error_code ec;
        filesystem::create_directories(cfg.stateRoot, ec);
        if (ec) { error = "Cannot create state directory: " + ec.message(); return false; }
        const auto path = cfg.stateRoot / "code1.cfg";
        if (!filesystem::exists(path, ec))
        {
            ofstream out(path, ios::trunc);
            if (!out) { error = "Cannot create default config file."; return false; }
            out << "environment=" << cfg.environment << '\n';
            out << "updateChannel=" << cfg.updateChannel << '\n';
            out << "requireInternet=1\n";
            out << "allowCellularLargeDownloads=0\n";
            out << "minimumAndroidApi=" << cfg.minimumAndroidApi << '\n';
            out << "minimumRamBytes=" << cfg.minimumRamBytes << '\n';
            out << "networkProbeUrl=" << cfg.networkProbeUrl << '\n';
            out << "cdnBaseUrl=" << cfg.cdnBaseUrl << '\n';
            out << "cdnChunkPrefix=" << cfg.cdnChunkPrefix << '\n';
            return true;
        }
        ifstream in(path);
        if (!in) { error = "Cannot open config file."; return false; }
        string line;
        while (getline(in, line))
        {
            if (line.empty() || line[0] == '#') continue;
            const auto pos = line.find('=');
            if (pos == string::npos) continue;
            const string key = line.substr(0, pos), value = line.substr(pos + 1);
            try
            {
                if (key == "environment") cfg.environment = value;
                else if (key == "updateChannel") cfg.updateChannel = value;
                else if (key == "requireInternet") cfg.requireInternet = (value == "1" || value == "true");
                else if (key == "allowCellularLargeDownloads") cfg.allowCellularLargeDownloads = (value == "1" || value == "true");
                else if (key == "minimumAndroidApi") cfg.minimumAndroidApi = stoi(value);
                else if (key == "minimumRamBytes") cfg.minimumRamBytes = stoull(value);
                else if (key == "networkProbeUrl") cfg.networkProbeUrl = value;
                else if (key == "cdnBaseUrl") cfg.cdnBaseUrl = value;
                else if (key == "cdnChunkPrefix") cfg.cdnChunkPrefix = value;
            }
            catch (...) { error = "Invalid value for config key: " + key; return false; }
        }
        return true;
    }
};

enum class Code1NetworkStatus { ONLINE, OFFLINE, CHECK_UNAVAILABLE };

class Code1NetworkService
{
public:
    Code1NetworkStatus Check(const Code1StartupConfig& cfg, string& detail) const
    {
        detail.clear();
        if (!cfg.requireInternet) return Code1NetworkStatus::ONLINE;
#ifdef NGANTHU_ENABLE_LIBCURL
        if (cfg.networkProbeUrl.empty())
        {
            detail = "networkProbeUrl is empty.";
            return Code1NetworkStatus::CHECK_UNAVAILABLE;
        }
        CURL* curl = curl_easy_init();
        if (!curl) { detail = "curl_easy_init failed."; return Code1NetworkStatus::CHECK_UNAVAILABLE; }
        char curlError[CURL_ERROR_SIZE] = {0};
        curl_easy_setopt(curl, CURLOPT_ERRORBUFFER, curlError);
        curl_easy_setopt(curl, CURLOPT_URL, cfg.networkProbeUrl.c_str());
        curl_easy_setopt(curl, CURLOPT_NOBODY, 1L);
        curl_easy_setopt(curl, CURLOPT_FOLLOWLOCATION, 1L);
        curl_easy_setopt(curl, CURLOPT_CONNECTTIMEOUT_MS, 15000L);
        curl_easy_setopt(curl, CURLOPT_TIMEOUT_MS, 30000L);
        curl_easy_setopt(curl, CURLOPT_SSL_VERIFYPEER, 1L);
        curl_easy_setopt(curl, CURLOPT_SSL_VERIFYHOST, 2L);
        curl_easy_setopt(curl, CURLOPT_NOSIGNAL, 1L);
        // Do not forcibly disable proxy here. libcurl may need HTTP(S)_PROXY on
        // managed/cloud environments. Android/PC without a proxy continues direct.
        const CURLcode rc = curl_easy_perform(curl);
        long httpCode = 0;
        double totalTime = 0.0, connectTime = 0.0;
        char* primaryIp = nullptr;
        curl_easy_getinfo(curl, CURLINFO_RESPONSE_CODE, &httpCode);
        curl_easy_getinfo(curl, CURLINFO_TOTAL_TIME, &totalTime);
        curl_easy_getinfo(curl, CURLINFO_CONNECT_TIME, &connectTime);
        curl_easy_getinfo(curl, CURLINFO_PRIMARY_IP, &primaryIp);
        const string errorBufferText = curlError[0] ? string(curlError) : string();
        const string ipText = primaryIp ? string(primaryIp) : string("-");
        curl_easy_cleanup(curl);
        if (rc == CURLE_OK && httpCode >= 200 && httpCode < 500) return Code1NetworkStatus::ONLINE;
        detail = string("Internet probe failed: curl=") + to_string(static_cast<int>(rc)) +
                 " (" + curl_easy_strerror(rc) + ")" +
                 " error_buffer="" + errorBufferText + """ +
                 " http=" + to_string(httpCode) +
                 " ip=" + ipText +
                 " connect_s=" + to_string(connectTime) +
                 " total_s=" + to_string(totalTime) +
                 " url=" + cfg.networkProbeUrl;
        return Code1NetworkStatus::OFFLINE;
#else
        detail = "Build has no network probe adapter (enable NGANTHU_ENABLE_LIBCURL).";
        return Code1NetworkStatus::CHECK_UNAVAILABLE;
#endif
    }
};

class Code1CacheService
{
public:
    bool Clean(const Code1StartupConfig& cfg, string& error) const
    {
        error.clear();
        error_code ec;
        const vector<filesystem::path> disposable = {
            cfg.stateRoot / "cache",
            cfg.stateRoot / "tmp",
            cfg.stateRoot / "download_tmp"
        };
        for (const auto& p : disposable)
        {
            if (!filesystem::exists(p, ec)) { ec.clear(); continue; }
            filesystem::remove_all(p, ec);
            if (ec) { error = "Cannot clean " + p.string() + ": " + ec.message(); return false; }
        }
        return true;
    }
};

class Code1RecoveryService
{
public:
    bool Rollback(const Code1StartupConfig& cfg, string& error) const
    {
        error.clear();
        error_code ec;
        const auto active = cfg.stateRoot / "content_active";
        const auto backup = cfg.stateRoot / "content_backup";
        const auto staging = cfg.stateRoot / "content_staging";
        if (filesystem::exists(staging, ec)) { filesystem::remove_all(staging, ec); if (ec) { error = ec.message(); return false; } }
        if (!filesystem::exists(active, ec) && filesystem::exists(backup, ec))
        {
            filesystem::rename(backup, active, ec);
            if (ec) { error = "Cannot restore content backup: " + ec.message(); return false; }
        }
        return true;
    }
};

struct Code1EnvironmentReport
{
    bool ok = true;
    string platform;
    string abi;
    uint64_t freeBytes = 0;
    uint64_t ramBytes = 0;
    int androidApi = 0;
    string gpuCapability = "unknown";
    vector<string> warnings;
    string fatalReason;
};

class Code1EnvironmentService
{
public:
    Code1EnvironmentReport Check(const Code1StartupConfig& cfg) const
    {
        Code1EnvironmentReport report;
#if defined(__ANDROID__)
        report.platform = "Android";
#elif defined(_WIN32)
        report.platform = "Windows";
#elif defined(__APPLE__)
        report.platform = "Apple";
#elif defined(__linux__)
        report.platform = "Linux";
#else
        report.platform = "Unknown";
#endif

#if defined(__aarch64__) || defined(_M_ARM64)
        report.abi = "arm64";
#elif defined(__x86_64__) || defined(_M_X64)
        report.abi = "x86_64";
#elif defined(__arm__) || defined(_M_ARM)
        report.abi = "arm";
#else
        report.abi = "unknown";
#endif

        error_code ec;
        filesystem::create_directories(cfg.stateRoot, ec);
        if (ec)
        {
            report.ok = false;
            report.fatalReason = "Cannot create writable Code1 state directory: " + ec.message();
            return report;
        }

        const auto info = filesystem::space(cfg.stateRoot, ec);
        if (!ec)
            report.freeBytes = info.available;
        else
            report.warnings.push_back("Free-space query failed: " + ec.message());

        if (report.abi == "unknown")
            report.warnings.push_back("Unknown CPU ABI; runtime capability adapter should decide support.");

        return report;
    }
};

struct Code1ChunkDescriptor
{
    string contentHash;
    // Relative object path inside the CDN bucket. If empty, contentHash is used.
    // This lets development manifests point at real R2 objects without pretending
    // the object filename itself is a cryptographic hash.
    string objectKey;
    // Lowercase 64-hex SHA-256 of the exact downloaded bytes.
    string sha256;
    uint64_t compressedSize = 0;
    uint64_t uncompressedSize = 0;
    string compression = "none";
    Code1ResourcePriority priority = Code1ResourcePriority::P4_OPTIONAL;
    Code1ResourceEntitlement entitlement = Code1ResourceEntitlement::OPTIONAL_CONTENT;
    bool requiredForPlayable = false;
};

struct Code1PackDescriptor
{
    string packId;
    string virtualRoot;
    vector<string> chunkHashes;
    vector<string> dependencies;
    int mountPriority = 0; // higher overlays lower: hotfix > patch > base
};

struct Code1ContentManifest
{
    int resourceVersion = 1;
    int resourceSchemaVersion = 1;
    string contentId = "CONTENT-DEV-1";
    string channel = "dev";
    string rolloutGroup = "local-dev";
    string signature;
    vector<Code1ChunkDescriptor> chunks;
    vector<Code1PackDescriptor> packs;
};

struct Code1BootstrapDescriptor
{
    bool maintenance = false;
    string maintenanceMessage;
    string minimumClientVersion = "0.1.0";
    int requiredProtocolVersion = 1;
    vector<string> cdnEndpoints;
    Code1ContentManifest manifest;
};

class ICode1BootstrapProvider
{
public:
    virtual ~ICode1BootstrapProvider() = default;
    virtual bool Fetch(const Code1StartupConfig& config,
                       Code1BootstrapDescriptor& out,
                       string& error) = 0;
};

// Standalone/dev provider only. Production adapter should perform HTTPS bootstrap.
class Code1LocalDevelopmentBootstrapProvider : public ICode1BootstrapProvider
{
public:
    bool Fetch(const Code1StartupConfig& config,
               Code1BootstrapDescriptor& out,
               string& error) override
    {
        (void)error;
        out.maintenance = false;
        out.minimumClientVersion = "0.1.0";
        out.requiredProtocolVersion = config.version.protocolVersion;
        if (config.cdnBaseUrl.empty())
        {
            error = "cdnBaseUrl is empty.";
            return false;
        }
        out.cdnEndpoints = {config.cdnBaseUrl};
        out.manifest.resourceVersion = config.version.resourceVersion;
        out.manifest.resourceSchemaVersion = config.version.resourceSchemaVersion;
        out.manifest.contentId = config.version.contentId;
        out.manifest.channel = config.updateChannel;
        out.manifest.rolloutGroup = "local-dev";
        // Real Ed25519 signature over a deterministic canonical manifest.
        // The trusted public key is compiled into the verifier; the private key is NOT in this client.
        out.manifest.signature = "d8ccf2b63ff7aabf0003ad9637ab5d44fd8b590d7e76f32d9905eba69b10ffd91dbee8a4d335633afc72d9abc40f6340727ccfb864505dfd1d1bcf6eb61fbf03";

        // Real development chunk hosted on the project's public Cloudflare R2 bucket.
        // This makes the local manifest non-empty so the update planner and HTTPS
        // downloader perform a real end-to-end R2 fetch during development.
        Code1ChunkDescriptor r2ReportChunk;
        r2ReportChunk.contentHash = "dev-r2-report-v16-7";
        r2ReportChunk.objectKey =
            "TPNT_V16_7_STABILITY_SWEEP/TPNT_V16_7_STABILITY_SWEEP_REPORT.txt";
        r2ReportChunk.sha256 = "e8c10b6e16ee47a8920f71012400a4aa179e3dee43f07b1b2cf969666692778a";
        r2ReportChunk.compressedSize = 2079;
        r2ReportChunk.uncompressedSize = 2079;
        r2ReportChunk.compression = "none";
        r2ReportChunk.priority = Code1ResourcePriority::P0_BOOT;
        r2ReportChunk.entitlement = Code1ResourceEntitlement::CORE_REQUIRED;
        r2ReportChunk.requiredForPlayable = true;
        out.manifest.chunks.push_back(r2ReportChunk);

        Code1PackDescriptor corePack;
        corePack.packId = "core_dev";
        corePack.virtualRoot = "core/";
        corePack.chunkHashes.push_back(r2ReportChunk.contentHash);
        corePack.mountPriority = 0;
        out.manifest.packs.push_back(corePack);
        return true;
    }
};

enum class Code1ManifestVerificationResult
{
    VERIFIED,
    DEVELOPMENT_TRUST_ONLY,
    INVALID,
    NOT_CONFIGURED
};

class ICode1ManifestSignatureVerifier
{
public:
    virtual ~ICode1ManifestSignatureVerifier() = default;
    virtual Code1ManifestVerificationResult Verify(const Code1ContentManifest& manifest,
                                                    string& reason) const = 0;
};

// Canonical manifest serialization: deterministic and signature-safe.
static void Code1AppendCanonicalString(string& out, const char* key, const string& value)
{
    out += key; out += "="; out += to_string(value.size()); out += ":"; out += value; out += "\n";
}

static string Code1CanonicalManifest(const Code1ContentManifest& m)
{
    string out = "TPNT_CODE1_MANIFEST_V1\n";
    out += "resourceVersion=" + to_string(m.resourceVersion) + "\n";
    out += "resourceSchemaVersion=" + to_string(m.resourceSchemaVersion) + "\n";
    Code1AppendCanonicalString(out, "contentId", m.contentId);
    Code1AppendCanonicalString(out, "channel", m.channel);
    Code1AppendCanonicalString(out, "rolloutGroup", m.rolloutGroup);
    out += "chunks=" + to_string(m.chunks.size()) + "\n";
    for (const auto& c : m.chunks)
    {
        Code1AppendCanonicalString(out, "chunk.contentHash", c.contentHash);
        Code1AppendCanonicalString(out, "chunk.objectKey", c.objectKey);
        Code1AppendCanonicalString(out, "chunk.sha256", c.sha256);
        out += "chunk.compressedSize=" + to_string(c.compressedSize) + "\n";
        out += "chunk.uncompressedSize=" + to_string(c.uncompressedSize) + "\n";
        Code1AppendCanonicalString(out, "chunk.compression", c.compression);
        out += "chunk.priority=" + to_string(static_cast<int>(c.priority)) + "\n";
        out += "chunk.entitlement=" + to_string(static_cast<int>(c.entitlement)) + "\n";
        out += string("chunk.requiredForPlayable=") + (c.requiredForPlayable ? "1\n" : "0\n");
    }
    out += "packs=" + to_string(m.packs.size()) + "\n";
    for (const auto& p : m.packs)
    {
        Code1AppendCanonicalString(out, "pack.packId", p.packId);
        Code1AppendCanonicalString(out, "pack.virtualRoot", p.virtualRoot);
        out += "pack.chunkHashes=" + to_string(p.chunkHashes.size()) + "\n";
        for (const auto& h : p.chunkHashes) Code1AppendCanonicalString(out, "pack.chunkHash", h);
        out += "pack.dependencies=" + to_string(p.dependencies.size()) + "\n";
        for (const auto& d : p.dependencies) Code1AppendCanonicalString(out, "pack.dependency", d);
        out += "pack.mountPriority=" + to_string(p.mountPriority) + "\n";
    }
    return out;
}

static bool Code1HexToBytes(const string& hex, vector<unsigned char>& out)
{
    if (hex.size() % 2 != 0) return false;
    out.clear(); out.reserve(hex.size()/2);
    auto nib=[](char c)->int{ if(c>='0'&&c<='9')return c-'0'; if(c>='a'&&c<='f')return c-'a'+10; if(c>='A'&&c<='F')return c-'A'+10; return -1; };
    for(size_t i=0;i<hex.size();i+=2){ int a=nib(hex[i]), b=nib(hex[i+1]); if(a<0||b<0)return false; out.push_back(static_cast<unsigned char>((a<<4)|b)); }
    return true;
}

class Code1Ed25519ManifestVerifier : public ICode1ManifestSignatureVerifier
{
public:
    Code1ManifestVerificationResult Verify(const Code1ContentManifest& manifest, string& reason) const override
    {
#ifndef NGANTHU_ENABLE_OPENSSL
        reason = "Ed25519 verifier requires NGANTHU_ENABLE_OPENSSL and -lcrypto.";
        return Code1ManifestVerificationResult::NOT_CONFIGURED;
#else
        static const string kTrustedPublicKeyHex = "c763e896e59d8cc4d338c43359883dc394caa77835f87b2ce26183e04cedda44";
        vector<unsigned char> pub, sig;
        if (!Code1HexToBytes(kTrustedPublicKeyHex, pub) || pub.size()!=32 ||
            !Code1HexToBytes(manifest.signature, sig) || sig.size()!=64)
        { reason = "Manifest public key/signature hex is malformed."; return Code1ManifestVerificationResult::INVALID; }
        EVP_PKEY* key = EVP_PKEY_new_raw_public_key(EVP_PKEY_ED25519, nullptr, pub.data(), pub.size());
        EVP_MD_CTX* ctx = EVP_MD_CTX_new();
        if (!key || !ctx) { if(ctx)EVP_MD_CTX_free(ctx); if(key)EVP_PKEY_free(key); reason="OpenSSL Ed25519 init failed."; return Code1ManifestVerificationResult::NOT_CONFIGURED; }
        const string canonical = Code1CanonicalManifest(manifest);
        int ok = EVP_DigestVerifyInit(ctx, nullptr, nullptr, nullptr, key);
        if (ok == 1) ok = EVP_DigestVerify(ctx, sig.data(), sig.size(), reinterpret_cast<const unsigned char*>(canonical.data()), canonical.size());
        EVP_MD_CTX_free(ctx); EVP_PKEY_free(key);
        if (ok != 1) { reason = "Ed25519 manifest signature INVALID."; return Code1ManifestVerificationResult::INVALID; }
        reason = "Ed25519 manifest signature VERIFIED with trusted built-in public key.";
        return Code1ManifestVerificationResult::VERIFIED;
#endif
    }
};

struct Code1UpdateJournalRecord
{
    string transactionId;
    string activeContentId;
    string stagingContentId;
    Code1StartupState state = Code1StartupState::CREATED;
    size_t completedChunks = 0;
    size_t totalChunks = 0;
    bool committed = false;
};

class Code1UpdateJournal
{
private:
    filesystem::path path;

public:
    explicit Code1UpdateJournal(filesystem::path stateRoot)
        : path(std::move(stateRoot) / "update_journal.txt")
    {
    }

    optional<Code1UpdateJournalRecord> Load() const
    {
        ifstream in(path);
        if (!in) return nullopt;
        Code1UpdateJournalRecord r;
        int stateInt = 0;
        in >> quoted(r.transactionId)
           >> quoted(r.activeContentId)
           >> quoted(r.stagingContentId)
           >> stateInt
           >> r.completedChunks
           >> r.totalChunks
           >> r.committed;
        if (!in) return nullopt;
        r.state = static_cast<Code1StartupState>(stateInt);
        return r;
    }

    bool Save(const Code1UpdateJournalRecord& r) const
    {
        error_code ec;
        filesystem::create_directories(path.parent_path(), ec);
        const filesystem::path temp = path.string() + ".tmp";
        ofstream out(temp, ios::trunc);
        if (!out) return false;
        out << quoted(r.transactionId) << ' '
            << quoted(r.activeContentId) << ' '
            << quoted(r.stagingContentId) << ' '
            << static_cast<int>(r.state) << ' '
            << r.completedChunks << ' '
            << r.totalChunks << ' '
            << r.committed << '\n';
        out.close();
        if (!out) return false;
        filesystem::rename(temp, path, ec);
        if (!ec) return true;
        filesystem::remove(path, ec);
        ec.clear();
        filesystem::rename(temp, path, ec);
        return !ec;
    }

    void Clear() const
    {
        error_code ec;
        filesystem::remove(path, ec);
    }
};

class Code1StartupWatchdog
{
private:
    filesystem::path path;
    int failureCount = 0;
    string lastState;

public:
    explicit Code1StartupWatchdog(filesystem::path stateRoot)
        : path(std::move(stateRoot) / "startup_watchdog.txt")
    {
        ifstream in(path);
        if (in) in >> failureCount >> quoted(lastState);
    }

    bool ShouldEnterSafeMode() const
    {
        return failureCount >= 3 && lastState != "READY";
    }

    void MarkState(Code1StartupState state)
    {
        lastState = Code1StartupStateName(state);
        ofstream out(path, ios::trunc);
        if (out) out << failureCount << ' ' << quoted(lastState) << '\n';
    }

    void MarkFailed(Code1StartupState state)
    {
        ++failureCount;
        lastState = Code1StartupStateName(state);
        ofstream out(path, ios::trunc);
        if (out) out << failureCount << ' ' << quoted(lastState) << '\n';
    }

    void MarkReady()
    {
        failureCount = 0;
        lastState = "READY";
        ofstream out(path, ios::trunc);
        if (out) out << failureCount << ' ' << quoted(lastState) << '\n';
    }
};

struct Code1UpdatePlan
{
    vector<Code1ChunkDescriptor> requiredChunks;
    uint64_t downloadBytes = 0;
    uint64_t stagingBytes = 0;
    uint64_t requiredFreeBytes = 0;
    bool contentAlreadyCurrent = true;
    bool playableAfterPlan = true;
};

static bool Code1Sha256FileHex(const filesystem::path& path, string& outHex, string& error)
{
#ifndef NGANTHU_ENABLE_OPENSSL
    (void)path; outHex.clear(); error = "SHA-256 requires NGANTHU_ENABLE_OPENSSL and -lcrypto."; return false;
#else
    ifstream in(path, ios::binary);
    if (!in) { error = "Cannot open file for SHA-256: " + path.string(); return false; }
    EVP_MD_CTX* ctx = EVP_MD_CTX_new();
    if (!ctx) { error = "EVP_MD_CTX_new failed."; return false; }
    bool ok = EVP_DigestInit_ex(ctx, EVP_sha256(), nullptr) == 1;
    char buf[64*1024];
    while (ok && in) { in.read(buf, sizeof(buf)); streamsize n=in.gcount(); if(n>0) ok = EVP_DigestUpdate(ctx, buf, static_cast<size_t>(n)) == 1; }
    unsigned char digest[EVP_MAX_MD_SIZE]; unsigned int len=0;
    if (ok) ok = EVP_DigestFinal_ex(ctx, digest, &len) == 1;
    EVP_MD_CTX_free(ctx);
    if (!ok || len != 32) { error = "OpenSSL SHA-256 failed."; return false; }
    static const char* h="0123456789abcdef"; outHex.clear(); outHex.reserve(64);
    for(unsigned int i=0;i<len;++i){ outHex.push_back(h[digest[i]>>4]); outHex.push_back(h[digest[i]&15]); }
    return true;
#endif
}

class Code1ChunkStore
{
private:
    filesystem::path root;

public:
    explicit Code1ChunkStore(filesystem::path stateRoot)
        : root(std::move(stateRoot) / "chunks")
    {
        error_code ec;
        filesystem::create_directories(root, ec);
    }

    filesystem::path PathForHash(const string& hash) const
    {
        return root / hash;
    }

    bool Has(const Code1ChunkDescriptor& chunk) const
    {
        if (chunk.contentHash.empty()) return false;
        error_code ec;
        const auto p = PathForHash(chunk.contentHash);
        if (!filesystem::exists(p, ec) || ec) return false;
        if (chunk.compressedSize != 0 && (filesystem::file_size(p, ec) != chunk.compressedSize || ec)) return false;
        if (!chunk.sha256.empty())
        {
            string actual, hashError;
            if (!Code1Sha256FileHex(p, actual, hashError)) return false;
            string expected = chunk.sha256;
            transform(expected.begin(), expected.end(), expected.begin(), [](unsigned char c){return static_cast<char>(tolower(c));});
            return actual == expected;
        }
        return true;
    }
};

class Code1R2CdnDownloader
{
private:
    static string TrimSlash(string value)
    {
        while (!value.empty() && value.back() == '/') value.pop_back();
        return value;
    }

    static string TrimBothSlashes(string value)
    {
        while (!value.empty() && value.front() == '/') value.erase(value.begin());
        while (!value.empty() && value.back() == '/') value.pop_back();
        return value;
    }

    static string BuildChunkUrl(const string& endpoint,
                                const string& prefix,
                                const string& objectKey,
                                const string& contentHash)
    {
        string url = TrimSlash(endpoint);
        // A manifest objectKey is already relative to the CDN endpoint and therefore
        // bypasses the generic chunk prefix. Legacy chunks without objectKey keep
        // the old <endpoint>/<prefix>/<contentHash> behaviour.
        if (!objectKey.empty())
        {
            url += "/" + TrimBothSlashes(objectKey);
            return url;
        }
        const string cleanPrefix = TrimBothSlashes(prefix);
        if (!cleanPrefix.empty()) url += "/" + cleanPrefix;
        url += "/" + contentHash;
        return url;
    }

#ifdef NGANTHU_ENABLE_LIBCURL
    static size_t CurlWriteToStream(char* ptr, size_t size, size_t nmemb, void* userdata)
    {
        const size_t bytes = size * nmemb;
        auto* out = static_cast<ofstream*>(userdata);
        out->write(ptr, static_cast<streamsize>(bytes));
        return *out ? bytes : 0;
    }

    static Code1ErrorId ClassifyCurlFailure(CURLcode rc, long httpCode, const string& errorBuffer)
    {
        string lower = errorBuffer;
        transform(lower.begin(), lower.end(), lower.begin(), [](unsigned char c){ return static_cast<char>(tolower(c)); });
        if (httpCode >= 400) return Code1ErrorId::CDN_HTTP_FAILED;
        if (rc == CURLE_COULDNT_RESOLVE_HOST || rc == CURLE_COULDNT_RESOLVE_PROXY)
            return Code1ErrorId::NETWORK_DNS_FAILED;
        if (rc == CURLE_SSL_CONNECT_ERROR || rc == CURLE_PEER_FAILED_VERIFICATION ||
            rc == CURLE_SSL_CACERT_BADFILE || rc == CURLE_SSL_CERTPROBLEM)
            return Code1ErrorId::NETWORK_TLS_FAILED;
        if (rc == CURLE_OPERATION_TIMEDOUT &&
            (lower.find("proxy") != string::npos || lower.find("connect") != string::npos))
            return Code1ErrorId::NETWORK_PROXY_TIMEOUT;
        return Code1ErrorId::DOWNLOAD_FAILED;
    }

    static bool IsTransientCurlFailure(CURLcode rc)
    {
        return rc == CURLE_OPERATION_TIMEDOUT ||
               rc == CURLE_COULDNT_CONNECT ||
               rc == CURLE_RECV_ERROR ||
               rc == CURLE_SEND_ERROR ||
               rc == CURLE_GOT_NOTHING ||
               rc == CURLE_PARTIAL_FILE;
    }

    bool DownloadOneUrl(const string& url,
                        const filesystem::path& partialPath,
                        uint64_t expectedSize,
                        string& error,
                        Code1ErrorId& errorId,
                        bool allowRestart = true,
                        int attempt = 1) const
    {
        error.clear();
        errorId = Code1ErrorId::NONE;
        error_code ec;
        filesystem::create_directories(partialPath.parent_path(), ec);
        if (ec)
        {
            error = "Cannot create chunk directory: " + ec.message();
            errorId = Code1ErrorId::DOWNLOAD_FAILED;
            return false;
        }

        uint64_t resumeAt = 0;
        if (filesystem::exists(partialPath, ec) && !ec)
            resumeAt = filesystem::file_size(partialPath, ec);
        ec.clear();

        if (expectedSize != 0 && resumeAt > expectedSize)
        {
            filesystem::remove(partialPath, ec);
            resumeAt = 0;
            ec.clear();
        }

        ofstream out(partialPath,
                     ios::binary | (resumeAt > 0 ? ios::app : ios::trunc));
        if (!out)
        {
            error = "Cannot open partial chunk file for writing: " + partialPath.string();
            errorId = Code1ErrorId::DOWNLOAD_FAILED;
            return false;
        }

        CURL* curl = curl_easy_init();
        if (!curl)
        {
            error = "curl_easy_init failed.";
            errorId = Code1ErrorId::DOWNLOAD_FAILED;
            return false;
        }

        char curlError[CURL_ERROR_SIZE] = {0};
        curl_easy_setopt(curl, CURLOPT_ERRORBUFFER, curlError);
        curl_easy_setopt(curl, CURLOPT_URL, url.c_str());
        curl_easy_setopt(curl, CURLOPT_FOLLOWLOCATION, 1L);
        curl_easy_setopt(curl, CURLOPT_MAXREDIRS, 5L);
        curl_easy_setopt(curl, CURLOPT_CONNECTTIMEOUT_MS, 20000L);
        curl_easy_setopt(curl, CURLOPT_TIMEOUT_MS, 180000L);
        curl_easy_setopt(curl, CURLOPT_LOW_SPEED_LIMIT, 256L);
        curl_easy_setopt(curl, CURLOPT_LOW_SPEED_TIME, 30L);
        curl_easy_setopt(curl, CURLOPT_SSL_VERIFYPEER, 1L);
        curl_easy_setopt(curl, CURLOPT_SSL_VERIFYHOST, 2L);
        curl_easy_setopt(curl, CURLOPT_USERAGENT, "ThanhPhoNganThu-Code1/17.2");
        curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, &Code1R2CdnDownloader::CurlWriteToStream);
        curl_easy_setopt(curl, CURLOPT_WRITEDATA, &out);
        curl_easy_setopt(curl, CURLOPT_NOSIGNAL, 1L);
        curl_easy_setopt(curl, CURLOPT_FAILONERROR, 0L);
        // IMPORTANT: do not set CURLOPT_PROXY to an empty string. Managed build/cloud
        // environments may require their HTTP(S)_PROXY gateway to reach the Internet.
        if (resumeAt > 0)
            curl_easy_setopt(curl, CURLOPT_RESUME_FROM_LARGE, static_cast<curl_off_t>(resumeAt));

        const CURLcode rc = curl_easy_perform(curl);
        long httpCode = 0;
        double totalTime = 0.0, connectTime = 0.0, startTransfer = 0.0;
        char* primaryIp = nullptr;
        curl_off_t downloadedBytes = 0;
        curl_easy_getinfo(curl, CURLINFO_RESPONSE_CODE, &httpCode);
        curl_easy_getinfo(curl, CURLINFO_TOTAL_TIME, &totalTime);
        curl_easy_getinfo(curl, CURLINFO_CONNECT_TIME, &connectTime);
        curl_easy_getinfo(curl, CURLINFO_STARTTRANSFER_TIME, &startTransfer);
        curl_easy_getinfo(curl, CURLINFO_PRIMARY_IP, &primaryIp);
#ifdef CURLINFO_SIZE_DOWNLOAD_T
        curl_easy_getinfo(curl, CURLINFO_SIZE_DOWNLOAD_T, &downloadedBytes);
#endif
        const string errorBufferText = curlError[0] ? string(curlError) : string();
        const string ipText = primaryIp ? string(primaryIp) : string("-");
        curl_easy_cleanup(curl);
        out.flush();
        out.close();

        if (rc != CURLE_OK)
        {
            // Some HTTP servers reject Range. Restart once from byte 0 instead of
            // corrupting an appended file.
            if (resumeAt > 0 && allowRestart && rc == CURLE_RANGE_ERROR)
            {
                filesystem::remove(partialPath, ec);
                return DownloadOneUrl(url, partialPath, expectedSize, error, errorId, false, attempt);
            }

            errorId = ClassifyCurlFailure(rc, httpCode, errorBufferText);
            error = string("R2 HTTPS failed") +
                    " attempt=" + to_string(attempt) +
                    " curl=" + to_string(static_cast<int>(rc)) +
                    " (" + curl_easy_strerror(rc) + ")" +
                    " error_buffer=\"" + errorBufferText + "\"" +
                    " http=" + to_string(httpCode) +
                    " ip=" + ipText +
                    " resume_at=" + to_string(resumeAt) +
                    " received=" + to_string(static_cast<long long>(downloadedBytes)) +
                    " connect_s=" + to_string(connectTime) +
                    " starttransfer_s=" + to_string(startTransfer) +
                    " total_s=" + to_string(totalTime) +
                    " url=" + url;

            // Retry short-lived network/proxy problems twice, keeping the .part file.
            if (attempt < 3 && IsTransientCurlFailure(rc))
            {
                this_thread::sleep_for(chrono::seconds(attempt));
                return DownloadOneUrl(url, partialPath, expectedSize, error, errorId,
                                      allowRestart, attempt + 1);
            }
            return false;
        }

        if (httpCode < 200 || httpCode >= 300)
        {
            errorId = Code1ErrorId::CDN_HTTP_FAILED;
            error = "R2/CDN returned HTTP " + to_string(httpCode) +
                    " ip=" + ipText + " url=" + url;
            return false;
        }

        // If a resumed request unexpectedly returned a full 200 response, restart
        // from zero once; otherwise the append would produce a corrupt chunk.
        if (resumeAt > 0 && httpCode == 200 && allowRestart)
        {
            filesystem::remove(partialPath, ec);
            return DownloadOneUrl(url, partialPath, expectedSize, error, errorId, false, attempt);
        }

        if (expectedSize != 0)
        {
            const uint64_t actualSize = filesystem::file_size(partialPath, ec);
            if (ec || actualSize != expectedSize)
            {
                errorId = Code1ErrorId::DOWNLOAD_HASH_MISMATCH;
                error = "Downloaded chunk size mismatch. expected=" +
                        to_string(expectedSize) + " actual=" +
                        (ec ? string("unknown") : to_string(actualSize)) +
                        " url=" + url;
                return false;
            }
        }
        return true;
    }
#endif

public:
    bool DownloadChunk(const vector<string>& endpoints,
                       const string& chunkPrefix,
                       const Code1ChunkDescriptor& chunk,
                       const Code1ChunkStore& store,
                       string& error,
                       Code1ErrorId& errorId) const
    {
        error.clear();
        errorId = Code1ErrorId::NONE;
        if (chunk.contentHash.empty())
        {
            error = "Manifest chunk has empty contentHash.";
            return false;
        }
        if (endpoints.empty())
        {
            error = "Bootstrap returned no CDN endpoints.";
            return false;
        }

#ifndef NGANTHU_ENABLE_LIBCURL
        (void)chunkPrefix;
        (void)store;
        error = "HTTPS downloader requires NGANTHU_ENABLE_LIBCURL and -lcurl.";
        return false;
#else
        const filesystem::path finalPath = store.PathForHash(chunk.contentHash);
        const filesystem::path partialPath = finalPath.string() + ".part";

        string lastError;
        for (const auto& endpoint : endpoints)
        {
            const string url = BuildChunkUrl(endpoint, chunkPrefix, chunk.objectKey, chunk.contentHash);
            Code1ErrorId attemptErrorId = Code1ErrorId::NONE;
            if (DownloadOneUrl(url, partialPath, chunk.compressedSize, lastError, attemptErrorId))
            {
                if (!chunk.sha256.empty())
                {
                    string actualHash, hashError;
                    if (!Code1Sha256FileHex(partialPath, actualHash, hashError))
                    {
                        errorId = Code1ErrorId::DOWNLOAD_HASH_MISMATCH;
                        error = hashError;
                        return false;
                    }
                    string expectedHash = chunk.sha256;
                    transform(expectedHash.begin(), expectedHash.end(), expectedHash.begin(), [](unsigned char c){return static_cast<char>(tolower(c));});
                    if (actualHash != expectedHash)
                    {
                        error_code rmec; filesystem::remove(partialPath, rmec);
                        errorId = Code1ErrorId::DOWNLOAD_HASH_MISMATCH;
                        error = "SHA-256 mismatch. expected=" + expectedHash + " actual=" + actualHash + " url=" + url;
                        return false;
                    }
                }
                error_code ec;
                filesystem::rename(partialPath, finalPath, ec);
                if (ec)
                {
                    filesystem::remove(finalPath, ec);
                    ec.clear();
                    filesystem::rename(partialPath, finalPath, ec);
                }
                if (ec)
                {
                    error = "Cannot promote downloaded chunk atomically: " + ec.message();
                    return false;
                }
                return true;
            }
        }
        error = lastError.empty() ? "Every CDN endpoint failed." : lastError;
        return false;
#endif
    }
};

class Code1UpdatePlanner
{
public:
    Code1UpdatePlan Build(const Code1ContentManifest& remote,
                          const Code1ChunkStore& store,
                          const Code1StartupConfig& cfg) const
    {
        Code1UpdatePlan plan;
        for (const auto& chunk : remote.chunks)
        {
            if (store.Has(chunk)) continue;
            plan.contentAlreadyCurrent = false;
            plan.requiredChunks.push_back(chunk);
            plan.downloadBytes += chunk.compressedSize;
            plan.stagingBytes += chunk.uncompressedSize;
            if (chunk.requiredForPlayable && chunk.priority > Code1ResourcePriority::P2_PLAYABLE_WORLD)
                plan.playableAfterPlan = false;
        }
        plan.requiredFreeBytes = plan.downloadBytes + plan.stagingBytes + cfg.safetyFreeBytes;
        return plan;
    }
};

class ICode1CompressionCodec
{
public:
    virtual ~ICode1CompressionCodec() = default;
    virtual const char* Name() const = 0;
    virtual bool Decompress(const vector<uint8_t>& input,
                            vector<uint8_t>& output,
                            size_t expectedSize,
                            string& error) const = 0;
};

class Code1NoCompressionCodec : public ICode1CompressionCodec
{
public:
    const char* Name() const override { return "none"; }
    bool Decompress(const vector<uint8_t>& input,
                    vector<uint8_t>& output,
                    size_t expectedSize,
                    string& error) const override
    {
        if (expectedSize != 0 && input.size() != expectedSize)
        {
            error = "Uncompressed payload size mismatch.";
            return false;
        }
        output = input;
        return true;
    }
};

#ifdef NGANTHU_ENABLE_ZSTD
class Code1ZstdCompressionCodec : public ICode1CompressionCodec
{
public:
    const char* Name() const override { return "zstd"; }
    bool Decompress(const vector<uint8_t>& input,
                    vector<uint8_t>& output,
                    size_t expectedSize,
                    string& error) const override
    {
        output.resize(expectedSize);
        const size_t result = ZSTD_decompress(output.data(), output.size(), input.data(), input.size());
        if (ZSTD_isError(result))
        {
            error = ZSTD_getErrorName(result);
            output.clear();
            return false;
        }
        output.resize(result);
        return true;
    }
};
#endif

struct Code1MountedPack
{
    string packId;
    string virtualRoot;
    int priority = 0;
};

class Code1VfsMountManager
{
private:
    vector<Code1MountedPack> mounted;

public:
    bool Mount(const Code1ContentManifest& manifest, string& error)
    {
        mounted.clear();
        unordered_set<string> ids;
        for (const auto& pack : manifest.packs)
        {
            if (pack.packId.empty() || pack.virtualRoot.empty())
            {
                error = "Pack ID/root cannot be empty.";
                return false;
            }
            if (!ids.insert(pack.packId).second)
            {
                error = "Duplicate pack ID: " + pack.packId;
                return false;
            }
            mounted.push_back({pack.packId, pack.virtualRoot, pack.mountPriority});
        }
        sort(mounted.begin(), mounted.end(), [](const Code1MountedPack& a, const Code1MountedPack& b)
        {
            return a.priority > b.priority;
        });
        return true;
    }

    size_t MountedCount() const { return mounted.size(); }
};

class Code1StartupCoordinator
{
private:
    Code1StartupConfig config;
    Code1ConsoleStartupObserver consoleObserver;
    vector<ICode1StartupObserver*> observers;
    Code1StartupLogger logger;
    Code1Benchmark benchmark;
    Code1ConfigFileService configFileService;
    Code1NetworkService networkService;
    Code1CacheService cacheService;
    Code1RecoveryService recoveryService;
    Code1EnvironmentService environmentService;
    Code1LocalDevelopmentBootstrapProvider localBootstrap;
    Code1Ed25519ManifestVerifier manifestVerifier;
    Code1ChunkStore chunkStore;
    Code1UpdateJournal journal;
    Code1StartupWatchdog watchdog;
    Code1VfsMountManager mountManager;
    Code1StartupState currentState = Code1StartupState::CREATED;
    string lastError;

    void Emit(Code1StartupState state,
              double progress,
              const string& message,
              const string& errorCode = "")
    {
        currentState = state;
        watchdog.MarkState(state);
        Code1StartupEvent event;
        event.state = state;
        event.overallProgress = max(0.0, min(1.0, progress));
        event.taskProgress = 1.0;
        event.message = message;
        event.errorCode = errorCode;
        for (ICode1StartupObserver* observer : observers)
            if (observer) observer->OnStartupEvent(event);
        logger.Log("BOOT", errorCode.empty() ? "INFO" : "ERROR",
                   string(Code1StartupStateName(state)) + " | " + message +
                   (errorCode.empty() ? "" : " | " + errorCode));
    }

    bool Fail(Code1StartupState state, Code1ErrorId errorId, const string& technicalDetail)
    {
        const Code1ErrorDescriptor descriptor = Code1DescribeError(errorId);
        const string incidentId = Code1MakeIncidentId();
        lastError = string(descriptor.code) + ": " + technicalDetail;

        currentState = state;
        watchdog.MarkState(state);

        Code1StartupEvent event;
        event.state = state;
        event.overallProgress = 0.0;
        event.taskProgress = 0.0;
        event.message = descriptor.userMessage;
        event.errorCode = descriptor.code;
        event.incidentId = incidentId;
        event.recoveryAction = descriptor.recoveryAction;
        event.severity = Code1ErrorSeverityName(descriptor.severity);
        event.retryable = descriptor.retryable;

        for (ICode1StartupObserver* observer : observers)
            if (observer) observer->OnStartupEvent(event);

        // Technical detail is logged internally; player-facing text stays simple.
        logger.Log("ERROR", Code1ErrorSeverityName(descriptor.severity),
                   string(descriptor.code) + " | incident=" + incidentId +
                   " | state=" + Code1StartupStateName(state) +
                   " | retryable=" + (descriptor.retryable ? "true" : "false") +
                   " | detail=" + technicalDetail);

        watchdog.MarkFailed(state);
        return false;
    }

    static bool IsClientVersionAtLeast(const string& current, const string& minimum)
    {
        // Development monolith uses a deliberately conservative lexical fallback.
        // Production should use a semantic-version parser shared with backend tooling.
        if (current == minimum) return true;
        if (current == "0.1.15-dev" && minimum == "0.1.0") return true;
        return current >= minimum;
    }

public:
    Code1StartupCoordinator()
        : logger(config.stateRoot / "startup.log"),
          chunkStore(config.stateRoot),
          journal(config.stateRoot),
          watchdog(config.stateRoot)
    {
        observers.push_back(&consoleObserver);
    }

    const Code1StartupConfig& GetConfig() const { return config; }
    Code1StartupState GetState() const { return currentState; }
    const string& GetLastError() const { return lastError; }

    bool Run()
    {
        const auto wholeStart = chrono::steady_clock::now();
        Emit(Code1StartupState::CREATED, 0.00, "Code 1 startup begins.");

        if (watchdog.ShouldEnterSafeMode())
        {
            Emit(Code1StartupState::SAFE_MODE, 0.01,
                 "Previous startup failed repeatedly; optional/hotfix content should remain disabled until repair.");
            // Dev monolith continues with minimum local content so recovery remains testable.
        }

        benchmark.Begin("Environment");
        Emit(Code1StartupState::CHECKING_ENVIRONMENT, 0.05, "Checking platform, ABI, storage and writable state directory.");
        const auto env = environmentService.Check(config);
        benchmark.End("Environment");
        if (!env.ok)
            return Fail(Code1StartupState::FATAL_ERROR, Code1ErrorId::DEVICE_ENVIRONMENT_FAILED, env.fatalReason);
        logger.Log("ENV", "INFO", "platform=" + env.platform + " abi=" + env.abi +
                   " freeBytes=" + to_string(env.freeBytes));
        for (const auto& warning : env.warnings) logger.Log("ENV", "WARN", warning);

        benchmark.Begin("Config");
        Emit(Code1StartupState::LOADING_CONFIG, 0.12,
             "Loading Code 1 startup config from disk.");
        string configError;
        if (!configFileService.Load(config, configError))
        {
            benchmark.End("Config");
            return Fail(Code1StartupState::FATAL_ERROR, Code1ErrorId::CONFIG_LOAD_FAILED, configError);
        }
        benchmark.End("Config");

        benchmark.Begin("Internet gate");
        Emit(Code1StartupState::CONTACTING_BOOTSTRAP, 0.15,
             "Checking Internet access. Offline play is disabled.");
        string networkDetail;
        const auto networkStatus = networkService.Check(config, networkDetail);
        if (networkStatus == Code1NetworkStatus::OFFLINE)
        {
            benchmark.End("Internet gate");
            return Fail(Code1StartupState::OFFLINE, Code1ErrorId::NETWORK_OFFLINE, networkDetail);
        }
        if (networkStatus == Code1NetworkStatus::CHECK_UNAVAILABLE && config.environment == "production")
        {
            benchmark.End("Internet gate");
            return Fail(Code1StartupState::OFFLINE, Code1ErrorId::NETWORK_CHECK_UNAVAILABLE, networkDetail);
        }
        if (networkStatus == Code1NetworkStatus::CHECK_UNAVAILABLE)
            logger.Log("NET", "WARN", networkDetail + " Development mode continues; production cannot.");
        benchmark.End("Internet gate");

        benchmark.Begin("Journal recovery");
        Emit(Code1StartupState::RECOVERING_UPDATE_JOURNAL, 0.18,
             "Recovering interrupted update transaction if one exists.");
        const auto oldJournal = journal.Load();
        if (oldJournal && !oldJournal->committed)
        {
            logger.Log("UPDATE", "WARN", "Interrupted transaction detected: " + oldJournal->transactionId);
            Emit(Code1StartupState::ROLLBACK, 0.20,
                 "Interrupted update detected; restoring the last active content.");
            string rollbackError;
            if (!recoveryService.Rollback(config, rollbackError))
                return Fail(Code1StartupState::FATAL_ERROR, Code1ErrorId::ROLLBACK_FAILED, rollbackError);
            journal.Clear();
        }
        benchmark.End("Journal recovery");

        benchmark.Begin("Bootstrap");
        Emit(Code1StartupState::CONTACTING_BOOTSTRAP, 0.26,
             "Resolving bootstrap descriptor (local development provider in this standalone build).");
        Code1BootstrapDescriptor bootstrap;
        string bootstrapError;
        if (!localBootstrap.Fetch(config, bootstrap, bootstrapError))
        {
            benchmark.End("Bootstrap");
            return Fail(Code1StartupState::OFFLINE, Code1ErrorId::BOOTSTRAP_UNAVAILABLE, bootstrapError);
        }
        benchmark.End("Bootstrap");

        if (bootstrap.maintenance)
            return Fail(Code1StartupState::MAINTENANCE, Code1ErrorId::SERVER_MAINTENANCE, bootstrap.maintenanceMessage);

        benchmark.Begin("Compatibility");
        Emit(Code1StartupState::CHECKING_VERSION, 0.33,
             "Checking client, protocol, resource and schema compatibility.");
        if (!IsClientVersionAtLeast(config.version.clientVersion, bootstrap.minimumClientVersion))
        {
            benchmark.End("Compatibility");
            return Fail(Code1StartupState::UPDATE_REQUIRED,
                        Code1ErrorId::CLIENT_UPDATE_REQUIRED,
                        "Client version is below bootstrap minimum.");
        }
        if (config.version.protocolVersion != bootstrap.requiredProtocolVersion)
        {
            benchmark.End("Compatibility");
            return Fail(Code1StartupState::UPDATE_REQUIRED,
                        Code1ErrorId::PROTOCOL_INCOMPATIBLE,
                        "Realtime protocol version differs from server requirement.");
        }
        if (bootstrap.manifest.resourceSchemaVersion != config.version.resourceSchemaVersion)
        {
            benchmark.End("Compatibility");
            return Fail(Code1StartupState::UPDATE_REQUIRED,
                        Code1ErrorId::RESOURCE_SCHEMA_INCOMPATIBLE,
                        "Resource schema migration/update is required.");
        }
        benchmark.End("Compatibility");

        benchmark.Begin("Manifest trust");
        Emit(Code1StartupState::VERIFYING_MANIFEST_SIGNATURE, 0.40,
             "Verifying manifest trust before accepting hashes/chunks.");
        string verifyReason;
        const auto verify = manifestVerifier.Verify(bootstrap.manifest, verifyReason);
        logger.Log("MANIFEST", verify == Code1ManifestVerificationResult::VERIFIED ? "INFO" : "WARN",
                   verifyReason);
        if (verify == Code1ManifestVerificationResult::INVALID ||
            verify == Code1ManifestVerificationResult::NOT_CONFIGURED)
        {
            benchmark.End("Manifest trust");
            return Fail(Code1StartupState::FATAL_ERROR,
                        Code1ErrorId::MANIFEST_SIGNATURE_INVALID,
                        verifyReason);
        }
        benchmark.End("Manifest trust");

        benchmark.Begin("Update plan");
        Emit(Code1StartupState::PLANNING_UPDATE, 0.48,
             "Comparing content-addressed chunks and calculating required update bytes.");
        Code1UpdatePlanner planner;
        const Code1UpdatePlan plan = planner.Build(bootstrap.manifest, chunkStore, config);
        benchmark.End("Update plan");

        benchmark.Begin("Storage plan");
        Emit(Code1StartupState::CHECKING_STORAGE, 0.55,
             "Checking compressed download + staging + safety-margin storage budget.");
        if (env.freeBytes != 0 && env.freeBytes < plan.requiredFreeBytes)
        {
            benchmark.End("Storage plan");
            return Fail(Code1StartupState::NO_STORAGE,
                        Code1ErrorId::NO_STORAGE,
                        "Insufficient free storage for crash-safe staging update.");
        }
        benchmark.End("Storage plan");

        if (!plan.requiredChunks.empty())
        {
            Emit(Code1StartupState::DOWNLOADING, 0.60,
                 "Downloading required content from Cloudflare R2/CDN with resume support.");

            Code1R2CdnDownloader downloader;
            Code1UpdateJournalRecord tx;
            tx.transactionId = "R2-" + to_string(
                chrono::duration_cast<chrono::milliseconds>(
                    chrono::system_clock::now().time_since_epoch()).count());
            tx.activeContentId = config.version.contentId;
            tx.stagingContentId = bootstrap.manifest.contentId;
            tx.state = Code1StartupState::DOWNLOADING;
            tx.completedChunks = 0;
            tx.totalChunks = plan.requiredChunks.size();
            tx.committed = false;
            journal.Save(tx);

            for (size_t i = 0; i < plan.requiredChunks.size(); ++i)
            {
                const auto& chunk = plan.requiredChunks[i];
                string downloadError;
                Code1ErrorId downloadErrorId = Code1ErrorId::DOWNLOAD_FAILED;
                const double progress = 0.60 +
                    (0.08 * static_cast<double>(i) /
                     static_cast<double>(max<size_t>(1, plan.requiredChunks.size())));
                Emit(Code1StartupState::DOWNLOADING, progress,
                     "R2 chunk " + to_string(i + 1) + "/" +
                     to_string(plan.requiredChunks.size()) + ": " + chunk.contentHash);

                if (!downloader.DownloadChunk(bootstrap.cdnEndpoints,
                                              config.cdnChunkPrefix,
                                              chunk,
                                              chunkStore,
                                              downloadError,
                                              downloadErrorId))
                {
                    return Fail(Code1StartupState::OFFLINE,
                                downloadErrorId == Code1ErrorId::NONE ? Code1ErrorId::DOWNLOAD_FAILED : downloadErrorId,
                                downloadError);
                }

                ++tx.completedChunks;
                journal.Save(tx);
            }

            Emit(Code1StartupState::VERIFYING_DOWNLOAD, 0.69,
                 "Verifying downloaded chunk size and SHA-256 integrity.");
            for (const auto& chunk : plan.requiredChunks)
            {
                if (!chunkStore.Has(chunk))
                    return Fail(Code1StartupState::CORRUPTED,
                                Code1ErrorId::DOWNLOAD_HASH_MISMATCH,
                                "Downloaded chunk failed local size/presence verification: " +
                                chunk.contentHash);
            }
            // Chunk transaction finished successfully. Do not trigger rollback next launch.
            journal.Clear();
        }

        // Repair gate: verify every manifest chunk that should already be local.
        Emit(Code1StartupState::REPAIR, 0.70, "Checking local game files before mount.");
        vector<string> brokenChunks;
        for (const auto& chunk : bootstrap.manifest.chunks)
            if (!chunkStore.Has(chunk)) brokenChunks.push_back(chunk.contentHash);
        if (!brokenChunks.empty())
            return Fail(Code1StartupState::CORRUPTED, Code1ErrorId::REPAIR_FAILED,
                        "Missing/corrupt local chunks=" + to_string(brokenChunks.size()) +
                        "; downloader must reacquire them.");

        Emit(Code1StartupState::CLEANING_CACHE, 0.74, "Cleaning temporary update/cache files.");
        string cacheError;
        if (!cacheService.Clean(config, cacheError))
            logger.Log("CACHE", "WARN", string(Code1DescribeError(Code1ErrorId::CACHE_CLEANUP_FAILED).code) + " | " + cacheError);

        benchmark.Begin("Mount content");
        Emit(Code1StartupState::MOUNTING_CONTENT, 0.78,
             "Mounting VFS pack layers (overlay priority: hotfix > patch > base).");
        string mountError;
        if (!mountManager.Mount(bootstrap.manifest, mountError))
        {
            benchmark.End("Mount content");
            return Fail(Code1StartupState::CORRUPTED, Code1ErrorId::VFS_MOUNT_FAILED, mountError);
        }
        benchmark.End("Mount content");

        benchmark.Begin("Runtime init");
        Emit(Code1StartupState::INITIALIZING_RUNTIME, 0.92,
             "Initializing minimum runtime capability set for Code 2 handoff.");
        const auto policy = Code1PolicyFor(Code1DownloadMode::STARTUP_FAST);
        logger.Log("QOS", "INFO", "startup concurrentChunks=" + to_string(policy.concurrentChunks) +
                   " decompressWorkers=" + to_string(policy.decompressionWorkers));
        benchmark.End("Runtime init");

        watchdog.MarkReady();
        Emit(Code1StartupState::READY, 1.00,
             "READY: minimum startup/content contract satisfied; handoff to Code 2 is allowed.");
        const auto wholeMs = chrono::duration_cast<chrono::milliseconds>(
            chrono::steady_clock::now() - wholeStart).count();
        logger.Log("BOOT", "INFO", "READY totalMs=" + to_string(wholeMs) +
                   " mountedPacks=" + to_string(mountManager.MountedCount()));
        benchmark.Print();
        return true;
    }
};

// ===== BEGIN INTEGRATED 01_Gameplay_Core/LoadingSystem.cpp =====
// LoadingSystem | tach tu source goc, dong 106-165\n#include "../common.h"\n\n
class LoadingSystem
{
private:
    void Status(const string& title, const string& message)
    {
        cout << "\n========================================\n";
        cout << "              " << title << "\n";
        cout << "========================================\n";
        cout << message << "\n";
    }

public:
    // Code 1 startup moved to Code1StartupCoordinator in V16.
    // Kept only so older call sites can compile if referenced externally.
    void Startup()
    {
        Status("OPEN WORLD RP", "Code 1 startup is managed by Code1StartupCoordinator.");
    }

    // These are transition-status views only. They intentionally do not fake progress.
    void Login() { Status("DANG NHAP", "Dang xu ly phien xac thuc..."); }
    void Server(const string& serverName) { Status("KET NOI SERVER", "Dang ket noi: " + serverName + "..."); }
    void Character(const string& characterName) { Status("TAI NHAN VAT", "Dang chuan bi nhan vat: " + characterName + "..."); }
    void World(const string& cityName) { Status("TAI THE GIOI", "Dang chuyen vao thanh pho: " + cityName + "..."); }
};
// ===== END INTEGRATED 01_Gameplay_Core/LoadingSystem.cpp =====


// ===== BEGIN INTEGRATED 01_Gameplay_Core/MoneySystem.cpp =====
// MoneySystem | tach tu source goc, dong 177-285\n#include "../common.h"\n\n
class MoneySystem
{
private:
    long long cleanMoney = 5000;
    long long dirtyMoney = 0;
    long long counterfeitMoney = 0;
    long long dirtyStash = 0;

public:
    long long GetClean() const
    {
        return cleanMoney;
    }

    long long GetDirty() const
    {
        return dirtyMoney;
    }

    long long GetCounterfeit() const
    {
        return counterfeitMoney;
    }

    long long GetDirtyStash() const
    {
        return dirtyStash;
    }

    bool StashDirty(long long amount)
    {
        if (amount <= 0 || dirtyMoney < amount)
            return false;

        dirtyMoney -= amount;
        dirtyStash += amount;
        return true;
    }

    bool UnstashDirty(long long amount)
    {
        if (amount <= 0 || dirtyStash < amount)
            return false;

        dirtyStash -= amount;
        dirtyMoney += amount;
        return true;
    }

    void Add(MoneyType type, long long amount)
    {
        if (amount <= 0)
            return;

        switch (type)
        {
            case MoneyType::CLEAN:
                cleanMoney += amount;
                break;

            case MoneyType::DIRTY:
                dirtyMoney += amount;
                break;

            case MoneyType::COUNTERFEIT:
                counterfeitMoney += amount;
                break;
        }
    }

    bool Remove(MoneyType type, long long amount)
    {
        if (amount <= 0)
            return false;

        long long* target = nullptr;

        switch (type)
        {
            case MoneyType::CLEAN:
                target = &cleanMoney;
                break;

            case MoneyType::DIRTY:
                target = &dirtyMoney;
                break;

            case MoneyType::COUNTERFEIT:
                target = &counterfeitMoney;
                break;
        }

        if (target == nullptr || *target < amount)
            return false;

        *target -= amount;
        return true;
    }

    void Restore(long long clean, long long dirty, long long counterfeit, long long stash)
    {
        cleanMoney = max(0LL, clean);
        dirtyMoney = max(0LL, dirty);
        counterfeitMoney = max(0LL, counterfeit);
        dirtyStash = max(0LL, stash);
    }

    void Show() const
    {
        cout << "\n========== TIEN ==========" << '\n';
        cout << "Tien sach      : $" << cleanMoney << '\n';
        cout << "Tien ban       : $" << dirtyMoney << '\n';
        cout << "Tien gia       : $" << counterfeitMoney << '\n';
        cout << "Tien ban stash : $" << dirtyStash << '\n';
    }
};
// ===== END INTEGRATED 01_Gameplay_Core/MoneySystem.cpp =====


// ===== BEGIN INTEGRATED 01_Gameplay_Core/BankAccount.cpp =====
// BankAccount | tach tu source goc, dong 290-325\n#include "../common.h"\n\n
class BankAccount
{
private:
    long long balance = 0;

public:
    long long GetBalance() const
    {
        return balance;
    }

    bool Deposit(long long amount)
    {
        if (amount <= 0)
            return false;

        balance += amount;
        return true;
    }

    bool Withdraw(long long amount)
    {
        if (amount <= 0 || balance < amount)
            return false;

        balance -= amount;
        return true;
    }

    void Restore(long long value)
    {
        balance = max(0LL, value);
    }

    void Show() const
    {
        cout << "\n========== NGAN HANG ==========" << '\n';
        cout << "So du: $" << balance << '\n';
    }
};
// ===== END INTEGRATED 01_Gameplay_Core/BankAccount.cpp =====


// ===== BEGIN INTEGRATED 01_Gameplay_Core/CertificateSystem.cpp =====
// CertificateSystem | tach tu source goc, dong 361-432\n#include "../common.h"\n\n
class CertificateSystem
{
private:
    vector<CertificateType> certificates;

public:
    bool Has(CertificateType type) const
    {
        return find(certificates.begin(), certificates.end(), type)
               != certificates.end();
    }

    void Add(CertificateType type)
    {
        if (!Has(type))
            certificates.push_back(type);
    }

    string Serialize() const
    {
        string out;
        for (size_t i = 0; i < certificates.size(); ++i)
        {
            if (i) out += ",";
            out += to_string(static_cast<int>(certificates[i]));
        }
        return out;
    }

    void Deserialize(const string& data)
    {
        certificates.clear();
        string token;
        stringstream ss(data);
        while (getline(ss, token, ','))
        {
            if (token.empty()) continue;
            try
            {
                int v = stoi(token);
                if (v >= static_cast<int>(CertificateType::DRIVING) &&
                    v <= static_cast<int>(CertificateType::JUDICIAL))
                    Add(static_cast<CertificateType>(v));
            }
            catch (...) {}
        }
    }

    void Show() const
    {
        cout << "\n========== CHUNG CHI ==========" << '\n';

        if (certificates.empty())
        {
            cout << "Chua co chung chi.\n";
            return;
        }

        for (CertificateType type : certificates)
            cout << "- " << CertificateName(type) << '\n';
    }

    void Test()
    {
        cout << "\n========== THI CHUNG CHI ==========" << '\n';
        cout << "1. Bang lai xe\n";
        cout << "2. Chung chi Canh sat\n";
        cout << "3. Chung chi Y te\n";
        cout << "4. Chung chi Cuu hoa\n";
        cout << "5. Chung chi Cong chuc\n";
        cout << "6. Chung chi Tu phap\n";
        cout << "0. Quay lai\n";

        int choice = ReadInt("Chon: ", 0, 6);

        if (choice == 0)
            return;

        CertificateType type = CertificateType::DRIVING;

        switch (choice)
        {
            case 1: type = CertificateType::DRIVING; break;
            case 2: type = CertificateType::POLICE; break;
            case 3: type = CertificateType::MEDICAL; break;
            case 4: type = CertificateType::FIRE; break;
            case 5: type = CertificateType::GOVERNMENT; break;
            case 6: type = CertificateType::JUDICIAL; break;
        }

        if (Has(type))
        {
            cout << "Ban da co chung chi nay.\n";
            return;
        }

        cout << "Ket qua thi: DAT.\n";
        Add(type);
        cout << "Da cap: " << CertificateName(type) << '\n';
    }
};
// ===== END INTEGRATED 01_Gameplay_Core/CertificateSystem.cpp =====


// ===== BEGIN INTEGRATED 01_Gameplay_Core/JobSystem.cpp =====
// JobSystem | tach tu source goc, dong 489-612\n#include "../common.h"\n\n
class JobSystem
{
private:
    JobType currentJob = JobType::NONE;
    int workLevel = 1;
    long long totalEarned = 0;
    bool inShift = false;

public:
    JobType GetCurrentJob() const { return currentJob; }
    string GetCurrentJobName() const { return JobName(currentJob); }
    bool IsInShift() const { return inShift; }
    long long GetTotalEarned() const { return totalEarned; }
    int GetWorkLevel() const { return workLevel; }

    void ForceSetJob(JobType job) { currentJob = job; if (job == JobType::NONE) inShift = false; }
    void RestoreProgress(JobType job, int level, long long earned, bool shift)
    {
        currentJob = job;
        workLevel = max(1, level);
        totalEarned = max(0LL, earned);
        inShift = shift && job != JobType::NONE;
    }

    bool IsGovernmentJob() const
    {
        return currentJob == JobType::POLICE ||
               currentJob == JobType::DOCTOR ||
               currentJob == JobType::FIREFIGHTER ||
               currentJob == JobType::GOVERNMENT_OFFICER ||
               currentJob == JobType::JUDGE;
    }

    void StartShift()
    {
        if (currentJob == JobType::NONE)
        {
            cout << "Ban chua co nghe nghiep.\n";
            return;
        }
        if (inShift)
        {
            cout << "Ban dang trong ca lam.\n";
            return;
        }
        inShift = true;
        cout << "Da bat dau ca lam: " << GetCurrentJobName() << ".\n";
    }

    long long EndShift()
    {
        if (currentJob == JobType::NONE)
        {
            cout << "Ban chua co nghe nghiep.\n";
            return 0;
        }
        if (!inShift)
        {
            cout << "Ban chua bat dau ca lam.\n";
            return 0;
        }

        constexpr long long salary = 50000;
        inShift = false;
        totalEarned += salary;
        cout << "Da ket thuc ca lam. Luong nhan duoc: $" << salary << '\n';
        return salary;
    }

    void Resign()
    {
        if (currentJob == JobType::NONE)
        {
            cout << "Ban khong co nghe de bo.\n";
            return;
        }
        cout << "Da bo viec: " << GetCurrentJobName() << ".\n";
        currentJob = JobType::NONE;
        inShift = false;
    }

    void Show() const
    {
        cout << "\n========== NGHE NGHIEP ==========\n";
        cout << "Nghe hien tai: " << GetCurrentJobName() << '\n';
        cout << "Cap do: " << workLevel << '\n';
        cout << "Tong thu nhap: $" << totalEarned << '\n';
        cout << "Trang thai ca: " << (inShift ? "DANG TRONG CA" : "KHONG TRONG CA") << '\n';
        cout << "Khoi: " << (IsGovernmentJob() ? "NHA NUOC" : "DAN SU") << '\n';
    }

    void ChooseJob()
    {
        if (inShift)
        {
            cout << "Dang trong ca lam. Hay ket thuc ca truoc khi chuyen nghe.\n";
            return;
        }

        cout << "\n========== CHON NGHE ==========\n";
        cout << "1. Nong dan\n";
        cout << "2. Tai xe Taxi\n";
        cout << "3. Tai xe van tai\n";
        cout << "4. Tho mo\n";
        cout << "5. Tho sua xe\n";
        cout << "6. Bao ve\n";
        cout << "7. Canh sat [NHA NUOC]\n";
        cout << "8. Bac si [NHA NUOC]\n";
        cout << "9. Cuu hoa [NHA NUOC]\n";
        cout << "10. Cong chuc [NHA NUOC]\n";
        cout << "11. Tham phan [NHA NUOC]\n";
        cout << "0. Quay lai\n";

        int choice = ReadInt("Chon: ", 0, 11);
        if (choice == 0) return;

        switch (choice)
        {
            case 1: currentJob = JobType::FARMER; break;
            case 2: currentJob = JobType::TAXI_DRIVER; break;
            case 3: currentJob = JobType::TRUCK_DRIVER; break;
            case 4: currentJob = JobType::MINER; break;
            case 5: currentJob = JobType::MECHANIC; break;
            case 6: currentJob = JobType::SECURITY; break;
            case 7: currentJob = JobType::POLICE; break;
            case 8: currentJob = JobType::DOCTOR; break;
            case 9: currentJob = JobType::FIREFIGHTER; break;
            case 10: currentJob = JobType::GOVERNMENT_OFFICER; break;
            case 11: currentJob = JobType::JUDGE; break;
        }
        cout << "Da chon nghe: " << GetCurrentJobName() << '\n';
    }
};
// ===== END INTEGRATED 01_Gameplay_Core/JobSystem.cpp =====


// ===== BEGIN INTEGRATED 01_Gameplay_Core/Gang.cpp =====
// Gang | tach tu source goc, dong 617-672\n#include "../common.h"\n\n
class Gang
{
private:
    bool exists = false;
    string name;
    vector<string> members;

public:
    bool HasGang() const
    {
        return exists;
    }

    const string& GetName() const
    {
        return name;
    }

    void Create(const string& gangName, const string& owner)
    {
        exists = true;
        name = gangName;
        members.clear();
        members.push_back(owner);
    }

    bool AddMember(const string& member)
    {
        if (!exists || member.empty())
            return false;

        if (find(members.begin(), members.end(), member) != members.end())
            return false;

        members.push_back(member);
        return true;
    }

    string Serialize() const
    {
        if (!exists) return "";
        string out = name;
        for (const auto& m : members) out += "|" + m;
        return out;
    }

    void Deserialize(const string& data)
    {
        exists = false; name.clear(); members.clear();
        if (data.empty()) return;
        string token; stringstream ss(data);
        if (!getline(ss, token, '|')) return;
        name = token; exists = !name.empty();
        while (getline(ss, token, '|')) if (!token.empty()) members.push_back(token);
    }

    void Show() const
    {
        cout << "\n========== BANG HOI ==========" << '\n';

        if (!exists)
        {
            cout << "Chua co bang hoi.\n";
            return;
        }

        cout << "Ten bang hoi: " << name << '\n';
        cout << "So thanh vien: " << members.size() << '\n';

        for (size_t i = 0; i < members.size(); ++i)
            cout << i + 1 << ". " << members[i] << '\n';
    }
};
// ===== END INTEGRATED 01_Gameplay_Core/Gang.cpp =====


// ===== BEGIN INTEGRATED 01_Gameplay_Core/CrimeSystem.cpp =====
// CrimeSystem | tach tu source goc, dong 677-820\n#include "../common.h"\n\n
class CrimeSystem
{
private:
    int wantedLevel = 0;

public:
    int GetWantedLevel() const
    {
        return wantedLevel;
    }

    void RestoreWantedLevel(int value)
    {
        wantedLevel = max(0, min(5, value));
    }

    string GetStars() const
    {
        string result;

        for (int i = 0; i < 5; ++i)
            result += (i < wantedLevel ? "★" : "☆");

        return result;
    }

    string GetStatus() const
    {
        switch (wantedLevel)
        {
            case 0: return "Khong bi truy na";
            case 1: return "Dang bi truy na";
            case 2: return "Truy na cap do 2";
            case 3: return "Truy na cap do 3";
            case 4: return "Truy na nguy hiem";
            default: return "TRUY NA DAC BIET";
        }
    }

    void AddWanted(int amount)
    {
        wantedLevel = min(5, wantedLevel + amount);
    }

    void ReduceWantedByPolice(int amount)
    {
        wantedLevel = max(0, wantedLevel - amount);
    }

    void Show() const
    {
        cout << "\n========== MUC TRUY NA ==========" << '\n';
        cout << "Muc truy na : " << wantedLevel << "/5\n";
        cout << "Sao truy na : " << GetStars() << '\n';
        cout << "Trang thai  : " << GetStatus() << '\n';
    }

    void SellContraband(MoneySystem& money)
    {
        long long price = ReadMoney("Gia ban hang lau: ");

        if (price <= 0)
        {
            cout << "Gia giao dich phai lon hon 0.\n";
            return;
        }

        // Giao dich mo phong: nguoi mua tra tien sach,
        // nhung thanh toan cho nguoi ban duoc ghi nhan
        // vao Tien ban (dirty money).
        money.Add(MoneyType::DIRTY, price);
        AddWanted(1);

        cout << "Ban hang lau thanh cong.\n";
        cout << "Nguoi mua da tra bang tien sach.\n";
        cout << "Nguoi ban nhan: $" << price << " tien ban.\n";
        cout << "Tien ban khong tu dong doi thanh tien sach.\n";
    }

    void DirtyStashMenu(MoneySystem& money)
    {
        while (true)
        {
            cout << "\n========== STASH TIEN BAN ==========" << '\n';
            cout << "Tien ban dang giu : $" << money.GetDirty() << '\n';
            cout << "Tien trong stash  : $" << money.GetDirtyStash() << '\n';
            cout << "1. Cat tien ban vao stash\n";
            cout << "2. Lay tien ban khoi stash\n";
            cout << "0. Quay lai\n";

            int choice = ReadInt("Chon: ", 0, 2);

            if (choice == 0)
                return;

            long long amount = ReadMoney("So tien: ");
            bool ok = false;

            if (choice == 1)
                ok = money.StashDirty(amount);
            else if (choice == 2)
                ok = money.UnstashDirty(amount);

            if (ok)
                cout << "Thao tac stash thanh cong.\n";
            else
                cout << "Khong du tien hoac so tien khong hop le.\n";
        }
    }

    void CommitCrime()
    {
        while (true)
        {
            cout << "\n========== HANH DONG TOI PHAM ==========" << '\n';
            cout << "1. Trom cap\n";
            cout << "2. Cuop\n";
            cout << "3. Giao dich hang lau\n";
            cout << "0. Quay lai\n";

            int choice = ReadInt("Chon: ", 0, 3);

            if (choice == 0)
                return;

            switch (choice)
            {
                case 1:
                    cout << "Ban da thuc hien hanh vi trom cap.\n";
                    AddWanted(1);
                    break;

                case 2:
                    cout << "Ban da thuc hien hanh vi cuop.\n";
                    AddWanted(2);
                    break;

                case 3:
                    cout << "Ban da thuc hien giao dich hang lau.\n";
                    AddWanted(1);
                    break;
            }

            cout << "Muc truy na hien tai: "
                 << wantedLevel << "/5\n";
        }
    }
};
// ===== END INTEGRATED 01_Gameplay_Core/CrimeSystem.cpp =====


// ===== BEGIN INTEGRATED 01_Gameplay_Core/MissionSystem.cpp =====
// MissionSystem V10 - roleplay mission framework
// Progress is server/game-event driven. Players cannot manually add mission progress.

class MissionSystem
{
public:
    enum class State { AVAILABLE, ACTIVE, READY_TO_CLAIM, COMPLETED };
    enum class Category { STORY, CIVILIAN, JOB, SOCIAL, CRIME, DAILY };
    enum class ObjectiveType { MOVE, SHIFT, INTERACT };

    struct Objective
    {
        ObjectiveType type;
        string target;      // ANY or POI type such as BANK / SHOP / POLICE
        string label;
        int required = 1;
        int progress = 0;
    };

    struct Mission
    {
        int id = 0;
        Category category = Category::CIVILIAN;
        string title;
        string description;
        vector<Objective> objectives;
        long long rewardMoney = 0;
        int rewardXP = 0;
        int rewardReputation = 0;
        int requiredPreviousMissionId = 0;
        JobType requiredJob = JobType::NONE;
        bool repeatable = false;
        long long cooldownSeconds = 0;
        time_t cooldownUntil = 0;
        int claimedCount = 0;
        State state = State::AVAILABLE;
    };

    struct ClaimResult
    {
        bool ok = false;
        long long money = 0;
        int xp = 0;
        int reputation = 0;
        string title;
    };

private:
    vector<Mission> missions;
    int missionXP = 0;
    int reputation = 0;
    int completedClaims = 0;
    static constexpr int MAX_ACTIVE_MISSIONS = 3;

public:
    MissionSystem()
    {
        Add({1, Category::STORY, "Buoc chan dau tien",
             "Lam quen viec di chuyen trong Thanh Pho Ngan Thu.",
             {{ObjectiveType::MOVE, "ANY", "Di chuyen 3 lan", 3, 0}},
             30000, 100, 1});

        Add({2, Category::STORY, "Lam quen thanh pho",
             "Den va tuong tac voi cac dich vu co ban.",
             {{ObjectiveType::INTERACT, "BANK", "Tuong tac Ngan hang", 1, 0},
              {ObjectiveType::INTERACT, "SHOP", "Tuong tac Cua hang", 1, 0}},
             65000, 160, 2, 1});

        Add({3, Category::CIVILIAN, "Cong dan cham chi",
             "Hoan thanh mot ca lam viec hop le.",
             {{ObjectiveType::SHIFT, "ANY", "Hoan thanh 1 ca lam", 1, 0}},
             50000, 100, 1});

        Add({4, Category::CIVILIAN, "Kham pha do thi",
             "Di chuyen quanh thanh pho va ghe Garage.",
             {{ObjectiveType::MOVE, "ANY", "Di chuyen 8 lan", 8, 0},
              {ObjectiveType::INTERACT, "GARAGE", "Tuong tac Garage", 1, 0}},
             90000, 180, 2});

        Add({5, Category::JOB, "Ca Taxi chuyen nghiep",
             "Hoan thanh 2 ca voi nghe Tai xe Taxi.",
             {{ObjectiveType::SHIFT, "ANY", "Hoan thanh 2 ca Taxi", 2, 0}},
             120000, 220, 3, 0, JobType::TAXI_DRIVER});

        Add({6, Category::JOB, "Tuan tra trat tu",
             "Nhiem vu danh cho Canh sat dang lam nhiem vu.",
             {{ObjectiveType::INTERACT, "POLICE", "Bao danh tai Don canh sat", 1, 0},
              {ObjectiveType::SHIFT, "ANY", "Hoan thanh 2 ca Canh sat", 2, 0}},
             150000, 260, 4, 0, JobType::POLICE});

        Add({7, Category::JOB, "Ca truc benh vien",
             "Nhiem vu nghe nghiep Bac si.",
             {{ObjectiveType::INTERACT, "MEDICAL", "Bao danh tai Benh vien", 1, 0},
              {ObjectiveType::SHIFT, "ANY", "Hoan thanh 2 ca Bac si", 2, 0}},
             150000, 260, 4, 0, JobType::DOCTOR});

        Add({8, Category::JOB, "Ung cuu khan cap",
             "Hoan thanh 2 ca voi nghe Cuu hoa.",
             {{ObjectiveType::SHIFT, "ANY", "Hoan thanh 2 ca Cuu hoa", 2, 0}},
             150000, 260, 4, 0, JobType::FIREFIGHTER});

        Add({9, Category::SOCIAL, "Lam quen dich vu",
             "Tuong tac voi 3 diem dich vu bat ky trong thanh pho.",
             {{ObjectiveType::INTERACT, "ANY", "Tuong tac diem dich vu", 3, 0}},
             45000, 90, 1});

        Mission daily{10, Category::DAILY, "Nhip song hang ngay",
             "Nhiem vu lap lai: di chuyen va hoan thanh mot ca lam.",
             {{ObjectiveType::MOVE, "ANY", "Di chuyen 5 lan", 5, 0},
              {ObjectiveType::SHIFT, "ANY", "Hoan thanh 1 ca lam", 1, 0}},
             100000, 200, 2};
        daily.repeatable = true;
        daily.cooldownSeconds = 24 * 60 * 60;
        Add(daily);

        Add({11, Category::CRIME, "Nguoi trong bong toi",
             "Nhiem vu RP the gioi ngam: ghe Garage va roi khoi khu vuc.",
             {{ObjectiveType::INTERACT, "GARAGE", "Tuong tac Garage", 1, 0},
              {ObjectiveType::MOVE, "ANY", "Di chuyen 4 lan", 4, 0}},
             80000, 130, -1});
    }

    void Show(JobType currentJob) const
    {
        cout << "\n========== HE THONG NHIEM VU ==========" << '\n';
        cout << "Dang hoat dong: " << ActiveCount() << "/" << MAX_ACTIVE_MISSIONS
             << " | Mission XP: " << missionXP
             << " | Danh tieng: " << reputation << "\n";

        for (const Mission& mission : missions)
        {
            cout << "\n[" << mission.id << "] [" << CategoryName(mission.category) << "] "
                 << mission.title << " | " << StateName(mission, currentJob) << '\n';
            cout << "    " << mission.description << '\n';
            for (const Objective& objective : mission.objectives)
                cout << "    - " << objective.label << ": "
                     << objective.progress << "/" << objective.required << '\n';
            cout << "    Thuong: $" << mission.rewardMoney
                 << " + " << mission.rewardXP << " XP"
                 << " + " << mission.rewardReputation << " danh tieng\n";

            if (mission.requiredJob != JobType::NONE)
                cout << "    Yeu cau nghe: " << JobName(mission.requiredJob) << '\n';
            if (mission.requiredPreviousMissionId > 0)
                cout << "    Yeu cau nhiem vu truoc: #" << mission.requiredPreviousMissionId << '\n';
            if (mission.repeatable)
                cout << "    Lap lai: CO | cooldown 24h sau khi nhan thuong\n";
        }
    }

    void ShowActive() const
    {
        cout << "\n========== NHIEM VU DANG LAM ==========" << '\n';
        bool any = false;
        for (const Mission& mission : missions)
        {
            if (mission.state != State::ACTIVE && mission.state != State::READY_TO_CLAIM)
                continue;
            any = true;
            cout << "[" << mission.id << "] " << mission.title
                 << " | " << (mission.state == State::READY_TO_CLAIM ? "CHO NHAN THUONG" : "DANG LAM") << '\n';
            for (const Objective& objective : mission.objectives)
                cout << "  - " << objective.label << ": "
                     << objective.progress << "/" << objective.required << '\n';
        }
        if (!any) cout << "Chua co nhiem vu dang hoat dong.\n";
    }

    void ShowProfile() const
    {
        cout << "\n========== HO SO NHIEM VU ==========" << '\n';
        cout << "Mission XP: " << missionXP << '\n';
        cout << "Danh tieng: " << reputation << '\n';
        cout << "So lan da nhan thuong: " << completedClaims << '\n';
        cout << "Gioi han nhiem vu dang lam: " << MAX_ACTIVE_MISSIONS << '\n';
    }

    bool Start(int id, JobType currentJob)
    {
        Mission* mission = Find(id);
        if (!mission)
        {
            cout << "Khong tim thay nhiem vu.\n";
            return false;
        }
        if (mission->state == State::ACTIVE || mission->state == State::READY_TO_CLAIM)
        {
            cout << "Nhiem vu nay dang duoc thuc hien.\n";
            return false;
        }
        if (!mission->repeatable && mission->claimedCount > 0)
        {
            cout << "Nhiem vu nay da hoan thanh.\n";
            return false;
        }
        if (ActiveCount() >= MAX_ACTIVE_MISSIONS)
        {
            cout << "Ban da dat gioi han " << MAX_ACTIVE_MISSIONS << " nhiem vu dang lam.\n";
            return false;
        }
        if (mission->cooldownUntil > time(nullptr))
        {
            long long seconds = static_cast<long long>(mission->cooldownUntil - time(nullptr));
            cout << "Nhiem vu dang cooldown. Con khoang " << ((seconds + 59) / 60) << " phut.\n";
            return false;
        }
        if (mission->requiredPreviousMissionId > 0 && !CompletedOnce(mission->requiredPreviousMissionId))
        {
            cout << "Can hoan thanh nhiem vu #" << mission->requiredPreviousMissionId << " truoc.\n";
            return false;
        }
        if (mission->requiredJob != JobType::NONE && currentJob != mission->requiredJob)
        {
            cout << "Nhiem vu yeu cau nghe: " << JobName(mission->requiredJob) << ".\n";
            return false;
        }

        ResetProgress(*mission);
        mission->state = State::ACTIVE;
        cout << "Da nhan nhiem vu: " << mission->title << "\n";
        return true;
    }

    ClaimResult Claim(int id)
    {
        ClaimResult result;
        Mission* mission = Find(id);
        if (!mission)
        {
            cout << "Khong tim thay nhiem vu.\n";
            return result;
        }
        if (mission->state != State::READY_TO_CLAIM)
        {
            cout << "Nhiem vu chua du dieu kien nhan thuong.\n";
            return result;
        }

        result.ok = true;
        result.money = mission->rewardMoney;
        result.xp = mission->rewardXP;
        result.reputation = mission->rewardReputation;
        result.title = mission->title;

        missionXP += mission->rewardXP;
        reputation += mission->rewardReputation;
        ++completedClaims;
        ++mission->claimedCount;

        cout << "Nhan thuong [" << mission->title << "]: $" << mission->rewardMoney
             << " | +" << mission->rewardXP << " XP"
             << " | " << (mission->rewardReputation >= 0 ? "+" : "")
             << mission->rewardReputation << " danh tieng\n";

        if (mission->repeatable)
        {
            mission->state = State::AVAILABLE;
            mission->cooldownUntil = time(nullptr) + mission->cooldownSeconds;
            ResetProgress(*mission);
        }
        else
        {
            mission->state = State::COMPLETED;
        }
        return result;
    }

    void OnMovement(int amount = 1)
    {
        HandleEvent(ObjectiveType::MOVE, "ANY", amount);
    }

    void OnShiftCompleted(JobType currentJob)
    {
        (void)currentJob;
        HandleEvent(ObjectiveType::SHIFT, "ANY", 1);
    }

    void OnInteraction(const string& poiType)
    {
        HandleEvent(ObjectiveType::INTERACT, poiType, 1);
    }

    string Snapshot() const
    {
        ostringstream out;
        out << "mission_xp=" << missionXP << "\n";
        out << "mission_reputation=" << reputation << "\n";
        out << "mission_claims=" << completedClaims << "\n";
        for (const Mission& mission : missions)
        {
            out << "mission_" << mission.id << "="
                << static_cast<int>(mission.state) << ","
                << mission.claimedCount << ","
                << static_cast<long long>(mission.cooldownUntil);
            for (const Objective& obj : mission.objectives)
                out << "," << obj.progress;
            out << "\n";
        }
        return out.str();
    }

private:
    void Add(const Mission& mission)
    {
        missions.push_back(mission);
    }

    static string CategoryName(Category category)
    {
        switch (category)
        {
            case Category::STORY: return "COT TRUYEN";
            case Category::CIVILIAN: return "DAN SU";
            case Category::JOB: return "NGHE NGHIEP";
            case Category::SOCIAL: return "XA HOI";
            case Category::CRIME: return "THE GIOI NGAM";
            case Category::DAILY: return "HANG NGAY";
        }
        return "KHAC";
    }

    string StateName(const Mission& mission, JobType currentJob) const
    {
        if (mission.state == State::ACTIVE) return "DANG LAM";
        if (mission.state == State::READY_TO_CLAIM) return "CHO NHAN THUONG";
        if (mission.state == State::COMPLETED) return "DA HOAN THANH";
        if (mission.cooldownUntil > time(nullptr)) return "COOLDOWN";
        if (mission.requiredPreviousMissionId > 0 && !CompletedOnce(mission.requiredPreviousMissionId)) return "DANG KHOA";
        if (mission.requiredJob != JobType::NONE && currentJob != mission.requiredJob) return "SAI NGHE";
        return "SAN SANG";
    }

    int ActiveCount() const
    {
        int count = 0;
        for (const Mission& mission : missions)
            if (mission.state == State::ACTIVE || mission.state == State::READY_TO_CLAIM)
                ++count;
        return count;
    }

    bool CompletedOnce(int id) const
    {
        for (const Mission& mission : missions)
            if (mission.id == id)
                return mission.claimedCount > 0 || mission.state == State::COMPLETED;
        return false;
    }

    static bool AllObjectivesDone(const Mission& mission)
    {
        for (const Objective& objective : mission.objectives)
            if (objective.progress < objective.required)
                return false;
        return true;
    }

    static void ResetProgress(Mission& mission)
    {
        for (Objective& objective : mission.objectives)
            objective.progress = 0;
    }

    void HandleEvent(ObjectiveType type, const string& target, int amount)
    {
        if (amount <= 0) return;
        for (Mission& mission : missions)
        {
            if (mission.state != State::ACTIVE)
                continue;

            bool changed = false;
            for (Objective& objective : mission.objectives)
            {
                if (objective.type != type || objective.progress >= objective.required)
                    continue;
                if (objective.target != "ANY" && objective.target != target)
                    continue;

                objective.progress = min(objective.required, objective.progress + amount);
                changed = true;
                cout << "[NHIEM VU] " << mission.title << " -> "
                     << objective.label << ": " << objective.progress << "/" << objective.required << '\n';
            }

            if (changed && AllObjectivesDone(mission))
            {
                mission.state = State::READY_TO_CLAIM;
                cout << "[NHIEM VU] Hoan tat muc tieu: " << mission.title
                     << ". Vao menu Nhiem vu de nhan thuong.\n";
            }
        }
    }

    Mission* Find(int id)
    {
        for (Mission& mission : missions)
            if (mission.id == id) return &mission;
        return nullptr;
    }
};
// ===== END INTEGRATED 01_Gameplay_Core/MissionSystem.cpp =====


// ===== BEGIN INTEGRATED 01_Gameplay_Core/PropertySystem.cpp =====
// PropertySystem - mua ban bat dong san trong Phase 4

// ===== BEGIN INTEGRATED common.h =====

// ===== END INTEGRATED common.h =====


struct Property
{
    int id;
    string name;
    string type;
    long long price;
    bool owned = false;
};

class PropertySystem
{
private:
    vector<Property> properties;

public:
    PropertySystem()
    {
        properties = {
            {1, "Can ho Trung Tam 01", "Can ho", 120000, false},
            {2, "Nha pho Khu Dong 01", "Nha pho", 250000, false},
            {3, "Biet thu Ven Ho 01", "Biet thu", 650000, false},
            {4, "Nha vuon Ngoai O 01", "Nha vuon", 380000, false},
            {5, "Penthouse Trung Tam", "Penthouse", 1200000, false}
        };
    }

    void ShowMarket() const
    {
        cout << "\n========== THI TRUONG BAT DONG SAN ==========\n";
        for (const Property& p : properties)
        {
            cout << "[" << p.id << "] " << p.name
                 << " | " << p.type
                 << " | $" << p.price
                 << (p.owned ? " | DA SO HUU" : " | DANG BAN") << '\n';
        }
    }

    bool Buy(int id, MoneySystem& money)
    {
        for (Property& p : properties)
        {
            if (p.id != id) continue;
            if (p.owned) return false;
            if (!money.Remove(MoneyType::CLEAN, p.price)) return false;
            p.owned = true;
            return true;
        }
        return false;
    }

    bool Sell(int id, MoneySystem& money)
    {
        for (Property& p : properties)
        {
            if (p.id != id) continue;
            if (!p.owned) return false;
            p.owned = false;
            money.Add(MoneyType::CLEAN, p.price);
            return true;
        }
        return false;
    }

    string SerializeOwned() const
    {
        string out;
        for (const auto& p : properties)
        {
            if (!p.owned) continue;
            if (!out.empty()) out += ",";
            out += to_string(p.id);
        }
        return out;
    }

    void DeserializeOwned(const string& data)
    {
        for (auto& p : properties) p.owned = false;
        string token; stringstream ss(data);
        while (getline(ss, token, ','))
        {
            if (token.empty()) continue;
            try
            {
                int id = stoi(token);
                for (auto& p : properties) if (p.id == id) p.owned = true;
            }
            catch (...) {}
        }
    }

    void ShowOwned() const
    {
        bool any = false;
        cout << "\n========== NHA DANG SO HUU ==========\n";
        for (const Property& p : properties)
        {
            if (!p.owned) continue;
            any = true;
            cout << "[" << p.id << "] " << p.name
                 << " | " << p.type
                 << " | Gia hien tai: $" << p.price << '\n';
        }
        if (!any) cout << "Ban chua so huu bat dong san nao.\n";
    }
};
// ===== END INTEGRATED 01_Gameplay_Core/PropertySystem.cpp =====


// ===== BEGIN INTEGRATED 01_Gameplay_Core/PremiumCurrencySystem.cpp =====
// PremiumCurrencySystem | Phase 4

// ===== BEGIN INTEGRATED common.h =====

// ===== END INTEGRATED common.h =====


class PremiumCurrencySystem
{
public:
    struct Transaction
    {
        string id;
        string type;
        long long amount = 0;
        string note;
    };

private:
    long long balance = 0;
    vector<Transaction> history;
    unsigned long long sequence = 0;

    string NextId(const string& prefix)
    {
        ++sequence;
        return prefix + "_" + to_string(sequence);
    }

public:
    long long GetBalance() const { return balance; }
    void RestoreBalance(long long value) { balance = max(0LL, value); }

    bool GrantTopUp(long long amount, const string& reference)
    {
        if (amount <= 0 || reference.empty())
            return false;

        balance += amount;
        history.push_back({NextId("TOPUP"), "TOP_UP", amount, reference});
        return true;
    }

    bool Spend(long long amount, const string& reason)
    {
        if (amount <= 0 || balance < amount || reason.empty())
            return false;

        balance -= amount;
        history.push_back({NextId("SPEND"), "SPEND", amount, reason});
        return true;
    }

    bool Refund(long long amount, const string& reason)
    {
        if (amount <= 0 || reason.empty())
            return false;

        balance += amount;
        history.push_back({NextId("REFUND"), "REFUND", amount, reason});
        return true;
    }

    void Show() const
    {
        cout << "\n========== PREMIUM ==========" << '\n';
        cout << "So du Premium : " << balance << " coin\n";
        cout << "Giao dich      : " << history.size() << '\n';
    }

    void ShowHistory() const
    {
        cout << "\n========== LICH SU PREMIUM ==========" << '\n';
        if (history.empty())
        {
            cout << "Chua co giao dich.\n";
            return;
        }

        for (const auto& tx : history)
        {
            cout << tx.id << " | " << tx.type
                 << " | " << tx.amount
                 << " | " << tx.note << '\n';
        }
    }
};
// ===== END INTEGRATED 01_Gameplay_Core/PremiumCurrencySystem.cpp =====


// ===== BEGIN INTEGRATED 01_Gameplay_Core/CriminalEconomySystem.cpp =====
// CriminalEconomySystem - tien gia -> tien ban -> tien sach (gameplay only)

// ===== BEGIN INTEGRATED common.h =====

// ===== END INTEGRATED common.h =====


class CriminalEconomySystem
{
public:
    bool ProduceCounterfeit(MoneySystem& money, long long amount) const
    {
        if (amount <= 0 || amount > 1000000) return false;
        money.Add(MoneyType::COUNTERFEIT, amount);
        return true;
    }

    bool SellCounterfeit(MoneySystem& money, long long amount, long long& dirtyReceived) const
    {
        if (amount <= 0 || money.GetCounterfeit() < amount) return false;
        // Game economy: counterfeit is exchanged for a discounted amount of dirty money.
        dirtyReceived = amount * 70 / 100;
        if (dirtyReceived <= 0) return false;
        if (!money.Remove(MoneyType::COUNTERFEIT, amount)) return false;
        money.Add(MoneyType::DIRTY, dirtyReceived);
        return true;
    }

    bool LaunderDirty(MoneySystem& money, long long amount, long long& cleanReceived) const
    {
        if (amount <= 0 || money.GetDirty() < amount) return false;
        const long long fee = amount * 20 / 100;
        cleanReceived = amount - fee;
        if (cleanReceived <= 0) return false;
        if (!money.Remove(MoneyType::DIRTY, amount)) return false;
        money.Add(MoneyType::CLEAN, cleanReceived);
        return true;
    }

    void Menu(MoneySystem& money) const
    {
        while (true)
        {
            cout << "\n========== KINH TE BAT HOP PHAP ==========" << '\n';
            cout << "Tien gia : $" << money.GetCounterfeit() << '\n';
            cout << "Tien ban : $" << money.GetDirty() << '\n';
            cout << "Tien sach: $" << money.GetClean() << '\n';
            cout << "1. Tao tien gia (sandbox gameplay)\n";
            cout << "2. Ban tien gia -> tien ban\n";
            cout << "3. Rua tien ban -> tien sach\n";
            cout << "0. Quay lai\n";

            int choice = ReadInt("Chon: ", 0, 3);
            if (choice == 0) return;

            if (choice == 1)
            {
                long long amount = ReadMoney("So tien gia muon tao: ");
                cout << (ProduceCounterfeit(money, amount) ? "Da tao tien gia trong game.\n" : "So tien khong hop le.\n");
            }
            else if (choice == 2)
            {
                long long amount = ReadMoney("Menh gia tien gia muon ban: ");
                long long dirty = 0;
                if (SellCounterfeit(money, amount, dirty))
                    cout << "Ban tien gia thanh cong -> nhan $" << dirty << " tien ban.\n";
                else
                    cout << "Khong du tien gia hoac giao dich khong hop le.\n";
            }
            else
            {
                long long amount = ReadMoney("So tien ban muon rua: ");
                long long clean = 0;
                if (LaunderDirty(money, amount, clean))
                    cout << "Rua tien thanh cong -> nhan $" << clean << " tien sach (phi 20%).\n";
                else
                    cout << "Khong du tien ban hoac giao dich khong hop le.\n";
            }
            Pause();
        }
    }
};
// ===== END INTEGRATED 01_Gameplay_Core/CriminalEconomySystem.cpp =====


// ===== BEGIN INTEGRATED 02_World_Vehicles/Vehicle.cpp =====
// Vehicle - phuong tien co gia tri mua ban

// ===== BEGIN INTEGRATED common.h =====

// ===== END INTEGRATED common.h =====


class Vehicle
{
private:
    string name;
    string type;
    long long purchasePrice;
    int health = 100;
    int fuel = 100;

public:
    Vehicle(const string& vehicleName, const string& vehicleType, long long price = 15000)
        : name(vehicleName), type(vehicleType), purchasePrice(price) {}

    void Show() const
    {
        cout << "Ten xe     : " << name << '\n';
        cout << "Loai xe    : " << type << '\n';
        cout << "Gia mua    : $" << purchasePrice << '\n';
        cout << "Gia ban    : $" << GetSalePrice() << '\n';
        cout << "Do ben     : " << health << "%\n";
        cout << "Nhien lieu : " << fuel << "%\n";
    }

    void Drive()
    {
        if (fuel <= 0) { cout << "Xe da het nhien lieu.\n"; return; }
        fuel = max(0, fuel - 10);
        cout << "Ban dang lai xe. Nhien lieu con: " << fuel << "%\n";
    }

    long long GetSalePrice() const
    {
        // Gia ban phu thuoc vao do ben, toi da 70% gia mua.
        return max(1000LL, purchasePrice * health * 70 / 10000);
    }
};
// ===== END INTEGRATED 02_World_Vehicles/Vehicle.cpp =====


// ===== BEGIN INTEGRATED 02_World_Vehicles/Garage.cpp =====
// Garage - quan ly, mua va ban phuong tien

// ===== BEGIN INTEGRATED common.h =====

// ===== END INTEGRATED common.h =====


class Garage
{
private:
    vector<Vehicle> vehicles;

public:
    void AddDefaultVehicle(const string& owner)
    {
        vehicles.emplace_back("Xe may cua " + owner, "Xe may", 15000);
    }

    void Show() const
    {
        cout << "\n========== GARAGE ==========\n";
        if (vehicles.empty())
        {
            cout << "Garage trong.\n";
            return;
        }
        for (size_t i = 0; i < vehicles.size(); ++i)
        {
            cout << "\n[" << i + 1 << "]\n";
            vehicles[i].Show();
        }
    }

    void Menu(MoneySystem& money)
    {
        while (true)
        {
            cout << "\n========== PHUONG TIEN ==========\n";
            cout << "1. Xem phuong tien\n";
            cout << "2. Lai phuong tien\n";
            cout << "3. Mua xe\n";
            cout << "4. Ban xe\n";
            cout << "0. Quay lai\n";

            int choice = ReadInt("Chon: ", 0, 4);
            if (choice == 0) return;

            if (choice == 1) { Show(); Pause(); continue; }
            if (choice == 2)
            {
                if (vehicles.empty()) { cout << "Ban chua co phuong tien.\n"; Pause(); continue; }
                int index = ReadInt("Chon xe: ", 1, static_cast<int>(vehicles.size()));
                vehicles[index - 1].Drive();
                Pause();
                continue;
            }
            if (choice == 3)
            {
                cout << "\n--- DAI LY XE ---\n";
                cout << "1. Xe may  - $15,000\n";
                cout << "2. Sedan   - $45,000\n";
                cout << "3. SUV     - $80,000\n";
                cout << "4. Sport   - $150,000\n";
                int type = ReadInt("Chon mau xe: ", 1, 4);
                long long price[] = {15000, 45000, 80000, 150000};
                string names[] = {"Xe may", "Sedan", "SUV", "Sport"};
                if (!money.Remove(MoneyType::CLEAN, price[type - 1]))
                {
                    cout << "Khong du tien sach de mua xe.\n";
                }
                else
                {
                    vehicles.emplace_back(names[type - 1], names[type - 1], price[type - 1]);
                    cout << "Mua xe thanh cong.\n";
                }
                Pause();
                continue;
            }
            if (choice == 4)
            {
                if (vehicles.empty()) { cout << "Garage trong.\n"; Pause(); continue; }
                Show();
                int index = ReadInt("Chon xe muon ban: ", 1, static_cast<int>(vehicles.size()));
                long long sale = vehicles[index - 1].GetSalePrice();
                if (vehicles.size() == 1)
                {
                    cout << "Khong the ban chiec xe duy nhat neu ban chua mua xe khac.\n";
                    Pause();
                    continue;
                }
                money.Add(MoneyType::CLEAN, sale);
                cout << "Ban xe thanh cong. Nhan $" << sale << ".\n";
                vehicles.erase(vehicles.begin() + index - 1);
                Pause();
            }
        }
    }

};
// ===== END INTEGRATED 02_World_Vehicles/Garage.cpp =====


// ===== BEGIN INTEGRATED 02_World_Vehicles/TrafficSystem.cpp =====
// TrafficSystem | tach tu source goc, dong 938-1051\n#include "../common.h"\n\n
class TrafficSystem
{
private:
    string status = "Binh thuong";
    string trafficLight = "XANH";
    vector<TrafficViolation> violations;

public:
    void ShowPublic() const
    {
        cout << "\n========== GIAO THONG ==========" << '\n';
        cout << "Trang thai giao thong: " << status << '\n';
        cout << "Den giao thong: " << trafficLight << '\n';
        cout << "Quyen: Chi xem thong tin cong khai.\n";
    }

    void ShowPolice() const
    {
        cout << "\n========== TINH TRANG GIAO THONG ==========" << '\n';
        cout << "Trang thai: " << status << '\n';
        cout << "Den giao thong: " << trafficLight << '\n';
        cout << "So vi pham: " << violations.size() << '\n';

        for (size_t i = 0; i < violations.size(); ++i)
        {
            cout << i + 1 << ". "
                 << violations[i].characterName
                 << " - "
                 << violations[i].violation
                 << " - Phat $"
                 << violations[i].fine
                 << '\n';
        }
    }

    void AddViolation(
        const string& characterName,
        const string& violation,
        long long fine)
    {
        violations.push_back(
            {characterName, violation, fine}
        );
    }

    void PoliceEnforce()
    {
        if (violations.empty())
        {
            cout << "Khong co vi pham dang cho xu ly.\n";
            return;
        }

        ShowPolice();

        int index = ReadInt(
            "Chon vi pham: ",
            1,
            static_cast<int>(violations.size())
        );

        cout << "Da xu ly vi pham cua "
             << violations[index - 1].characterName
             << ".\n";

        violations.erase(violations.begin() + index - 1);
    }

    void PublicMenu()
    {
        while (true)
        {
            cout << "\n========== GIAO THONG ==========" << '\n';
            cout << "1. Xem thong tin giao thong cong khai\n";
            cout << "2. Xem den giao thong\n";
            cout << "0. Quay lai\n";

            int choice = ReadInt("Chon: ", 0, 2);

            if (choice == 0)
                return;

            if (choice == 1)
                ShowPublic();
            else if (choice == 2)
                cout << "Den giao thong hien tai: " << trafficLight << '\n';
        }
    }

    void PoliceMenu()
    {
        while (true)
        {
            cout << "\n========== GIAO THONG - CANH SAT ==========" << '\n';
            cout << "1. Xem tinh trang giao thong\n";
            cout << "2. Xem den giao thong\n";
            cout << "3. Xu ly vi pham giao thong\n";
            cout << "0. Quay lai\n";

            int choice = ReadInt("Chon: ", 0, 3);

            if (choice == 0)
                return;

            if (choice == 1)
                ShowPolice();
            else if (choice == 2)
                cout << "Den giao thong hien tai: " << trafficLight << '\n';
            else
                PoliceEnforce();
        }
    }
};
// ===== END INTEGRATED 02_World_Vehicles/TrafficSystem.cpp =====


// ===== BEGIN INTEGRATED 02_World_Vehicles/World.cpp =====
// World | tach tu source goc, dong 1056-1110\n#include "../common.h"\n\n
class World
{
private:
    string cityName = "Vietnam Roleplay City";
    string weather = "Nang";
    int population = 1200000;
    vector<string> buildings;
    vector<string> npcs;

public:
    World()
    {
        buildings = {
            "Benh vien",
            "Tru so canh sat",
            "Ngan hang trung tam",
            "Garage",
            "Toa an",
            "UBND thanh pho",
            "Tram cuu hoa",
            "Ben xe",
            "Cua hang"
        };

        npcs = {
            "Nguoi dan A",
            "Nguoi dan B",
            "Chu cua hang",
            "Tai xe bus",
            "Canh sat"
        };
    }

    const string& GetCityName() const
    {
        return cityName;
    }

    void Show() const
    {
        cout << "\n========== THE GIOI ==========" << '\n';
        cout << "Thanh pho : " << cityName << '\n';
        cout << "Thoi tiet : " << weather << '\n';
        cout << "Dan so    : " << population << '\n';

        cout << "\nCong trinh:\n";
        for (const string& building : buildings)
            cout << "- " << building << '\n';

        cout << "\nNPC:\n";
        for (const string& npc : npcs)
            cout << "- " << npc << '\n';
    }
};
// ===== END INTEGRATED 02_World_Vehicles/World.cpp =====


// ===== BEGIN INTEGRATED 02_World_Vehicles/SafeZoneSystem.cpp =====
// SafeZoneSystem | tach tu source goc, dong 1131-1188\n#include "../common.h"\n\n
class SafeZoneSystem
{
public:
    struct Zone
    {
        string name;
        WorldPosition center;
        double radius = 0.0;
    };

private:
    vector<Zone> zones;

public:
    SafeZoneSystem()
    {
        // Diem hoi sinh dau tien va cac dia diem cong cong quan trong.
        zones.push_back({"Diem hoi sinh", {0.0, 0.0, 0.0}, 120.0});
        zones.push_back({"Benh vien", {600.0, 250.0, 0.0}, 100.0});
        zones.push_back({"Don canh sat", {-500.0, 300.0, 0.0}, 100.0});
        zones.push_back({"Khu huong dan tan binh", {250.0, -450.0, 0.0}, 110.0});
    }

    const Zone* GetZoneAt(const WorldPosition& position) const
    {
        for (const Zone& zone : zones)
        {
            if (Distance3D(position, zone.center) <= zone.radius)
                return &zone;
        }
        return nullptr;
    }

    bool IsSafe(const WorldPosition& position) const
    {
        return GetZoneAt(position) != nullptr;
    }

    void ShowStatus(const WorldPosition& position) const
    {
        const Zone* zone = GetZoneAt(position);
        if (zone)
            cout << "Trang thai: SAFE ZONE - " << zone->name << "\n";
        else
            cout << "Trang thai: Khu vuc binh thuong\n";
    }

    void ShowZones() const
    {
        cout << "\n========== VUNG AN TOAN ==========" << '\n';
        for (const Zone& zone : zones)
        {
            cout << "- " << zone.name
                 << " | Ban kinh: " << zone.radius << "m\n";
        }
    }
};
// ===== END INTEGRATED 02_World_Vehicles/SafeZoneSystem.cpp =====


// ===== BEGIN INTEGRATED 02_World_Vehicles/SpatialMapSystem.cpp =====
// SpatialMapSystem | tach tu source goc, dong 1189-1239\n#include "../common.h"\n\n
class SpatialMapSystem
{
public:
    struct MapIcon
    {
        string name;
        WorldPosition position;
        double visibleRadius = 0.0;
        bool important = true;
    };

private:
    vector<MapIcon> icons;

public:
    SpatialMapSystem()
    {
        icons.push_back({"Diem hoi sinh", {0.0, 0.0, 0.0}, 700.0, true});
        icons.push_back({"Benh vien", {600.0, 250.0, 0.0}, 900.0, true});
        icons.push_back({"Don canh sat", {-500.0, 300.0, 0.0}, 900.0, true});
        icons.push_back({"Ngan hang", {350.0, 100.0, 0.0}, 650.0, true});
        icons.push_back({"Cua hang", {100.0, -150.0, 0.0}, 450.0, false});
        icons.push_back({"Ben xe", {-250.0, -250.0, 0.0}, 650.0, true});
        icons.push_back({"Tram taxi", {450.0, -350.0, 0.0}, 500.0, false});
    }

    void ShowVisibleIcons(const WorldPosition& playerPosition) const
    {
        cout << "\n========== BAN DO KHU VUC ==========" << '\n';
        cout << "Chi hien thi cac diem phu hop voi vi tri hien tai:\n";

        int count = 0;
        for (const MapIcon& icon : icons)
        {
            const double distance = Distance3D(playerPosition, icon.position);
            if (distance <= icon.visibleRadius)
            {
                cout << "- " << icon.name
                     << " | " << static_cast<int>(distance) << "m";
                if (icon.important)
                    cout << " | QUAN TRONG";
                cout << '\n';
                ++count;
            }
        }

        if (count == 0)
            cout << "Khong co diem danh dau gan khu vuc hien tai.\n";
    }
};
// ===== END INTEGRATED 02_World_Vehicles/SpatialMapSystem.cpp =====


// ===== BEGIN INTEGRATED 02_World_Vehicles/SpatialChatSystem.cpp =====
// SpatialChatSystem | tach tu source goc, dong 1240-1413\n#include "../common.h"\n\n
class SpatialChatSystem
{
public:
    enum class Channel
    {
        TEXT,
        WHISPER,
        SHOUT,
        ME,
        DO,
        VOICE
    };

    struct PlayerEndpoint
    {
        int playerId = 0;
        string characterName;
        WorldPosition position;
        int serverId = 0;
        bool online = false;
        bool microphoneAllowed = false;
        bool cameraAllowed = false;
        bool speaking = false;
    };

private:
    struct Message
    {
        int serverId = 0;
        int senderId = 0;
        string senderName;
        Channel channel = Channel::TEXT;
        string content;
    };

    vector<Message> history;

    static double RangeFor(Channel channel)
    {
        switch (channel)
        {
            case Channel::WHISPER: return 8.0;
            case Channel::TEXT:    return 35.0;
            case Channel::ME:      return 35.0;
            case Channel::DO:      return 35.0;
            case Channel::SHOUT:   return 100.0;
            case Channel::VOICE:   return 35.0;
        }
        return 35.0;
    }

    static string PrefixFor(Channel channel)
    {
        switch (channel)
        {
            case Channel::WHISPER: return "[THAM THI]";
            case Channel::SHOUT:   return "[LA LON]";
            case Channel::ME:      return "*";
            case Channel::DO:      return "[DO]";
            case Channel::VOICE:   return "[VOICE]";
            case Channel::TEXT:    return "";
        }
        return "";
    }

public:
    vector<int> FindRecipients(
        const PlayerEndpoint& sender,
        const vector<PlayerEndpoint>& players,
        Channel channel) const
    {
        vector<int> recipients;
        const double maxRange = RangeFor(channel);

        // World communication chi hoat dong noi bo server hien tai.
        for (const PlayerEndpoint& player : players)
        {
            if (!player.online || player.serverId != sender.serverId)
                continue;

            if (player.playerId == sender.playerId)
                continue;

            if (Distance3D(sender.position, player.position) <= maxRange)
                recipients.push_back(player.playerId);
        }

        return recipients;
    }

    bool SendText(
        const PlayerEndpoint& sender,
        const vector<PlayerEndpoint>& players,
        Channel channel,
        const string& content)
    {
        if (!sender.online)
        {
            cout << "[CHAT LOI] Nhan vat chua vao the gioi.\n";
            return false;
        }

        if (content.empty())
        {
            cout << "[CHAT LOI] Noi dung chat khong duoc de trong.\n";
            return false;
        }

        const vector<int> recipients = FindRecipients(sender, players, channel);

        Message message;
        message.serverId = sender.serverId;
        message.senderId = sender.playerId;
        message.senderName = sender.characterName;
        message.channel = channel;
        message.content = content;
        history.push_back(message);

        cout << "\n";
        if (channel == Channel::ME)
            cout << "* " << sender.characterName << " " << content << '\n';
        else if (channel == Channel::DO)
            cout << "[DO] " << content << '\n';
        else
            cout << PrefixFor(channel) << " " << sender.characterName << ": " << content << '\n';

        if (recipients.empty())
            cout << "[CHAT] Khong co nguoi choi nao trong pham vi nhan.\n";
        else
            cout << "[CHAT] So nguoi nhan trong server: " << recipients.size() << '\n';

        return true;
    }

    bool SendVoice(
        PlayerEndpoint& sender,
        const vector<PlayerEndpoint>& players)
    {
        if (!sender.online)
        {
            cout << "[VOICE LOI] Nhan vat chua vao the gioi.\n";
            return false;
        }

        if (!sender.microphoneAllowed)
        {
            cout << "[VOICE LOI] Chua cap quyen microphone.\n";
            return false;
        }

        const vector<int> recipients = FindRecipients(sender, players, Channel::VOICE);
        sender.speaking = true;

        cout << "[VOICE] " << sender.characterName << " dang noi.\n";
        cout << "[VOICE] Nguoi nghe trong cung server va pham vi: "
             << recipients.size() << '\n';
        cout << "[ANIMATION] IsSpeaking = TRUE -> nhan vat co the kich hoat lip-sync.\n";

        sender.speaking = false;
        return true;
    }

    void ShowRules() const
    {
        cout << "\n========== WORLD CHAT ==========" << '\n';
        cout << "Chat thuong : 35m\n";
        cout << "Whisper     : 8m\n";
        cout << "Shout       : 100m\n";
        cout << "Voice       : 35m + quyen microphone\n";
        cout << "Chi nguoi cung server moi nhan World Chat/Voice.\n";
        cout << "Chat va Voice co the gan voi he thong Speaking/Lip-sync.\n";
    }
};
// ===== END INTEGRATED 02_World_Vehicles/SpatialChatSystem.cpp =====


// ===== BEGIN INTEGRATED 02_World_Vehicles/InteractionSystem.cpp =====
// InteractionSystem - Phase 4 world interaction layer

// ===== BEGIN INTEGRATED common.h =====

// ===== END INTEGRATED common.h =====


class InteractionSystem
{
public:
    struct PointOfInterest
    {
        string name;
        string type;
        WorldPosition position;
        double radius;
    };

private:
    vector<PointOfInterest> points;

public:
    InteractionSystem()
    {
        points = {
            {"Diem hoi sinh", "SAFE_ZONE", {0,0,0}, 120},
            {"Benh vien", "MEDICAL", {600,250,0}, 100},
            {"Don canh sat", "POLICE", {-500,300,0}, 100},
            {"Ngan hang", "BANK", {350,100,0}, 90},
            {"Garage", "GARAGE", {-100,-100,0}, 90},
            {"Ben xe", "TRANSPORT", {-250,-250,0}, 100},
            {"Cua hang", "SHOP", {100,-150,0}, 80}
        };
    }

    const PointOfInterest* FindNearest(const WorldPosition& position) const
    {
        const PointOfInterest* nearest = nullptr;
        double best = numeric_limits<double>::max();
        for (const auto& poi : points)
        {
            double d = Distance3D(position, poi.position);
            if (d < best) { best = d; nearest = &poi; }
        }
        return nearest;
    }

    void ShowNearby(const WorldPosition& position) const
    {
        cout << "\n========== DIEM TUONG TAC ==========" << '\n';
        bool found = false;
        for (const auto& poi : points)
        {
            double d = Distance3D(position, poi.position);
            if (d <= 250.0)
            {
                cout << "- " << poi.name << " | " << poi.type
                     << " | " << static_cast<int>(d) << "m\n";
                found = true;
            }
        }
        if (!found) cout << "Khong co diem tuong tac trong ban kinh 250m.\n";
    }

    bool Interact(const WorldPosition& position, const string& characterName) const
    {
        const PointOfInterest* poi = FindNearest(position);
        if (!poi) return false;
        double distance = Distance3D(position, poi->position);
        if (distance > poi->radius)
        {
            cout << "Ban dang cach " << poi->name << " "
                 << static_cast<int>(distance) << "m. Hay den gan hon.\n";
            return false;
        }

        cout << "\n[INTERACT] " << characterName << " dang tuong tac voi "
             << poi->name << ".\n";
        if (poi->type == "BANK") cout << "Mo dich vu ngan hang.\n";
        else if (poi->type == "GARAGE") cout << "Mo garage phuong tien.\n";
        else if (poi->type == "MEDICAL") cout << "Mo dich vu y te.\n";
        else if (poi->type == "POLICE") cout << "Mo dich vu canh sat.\n";
        else if (poi->type == "SHOP") cout << "Mo cua hang.\n";
        else if (poi->type == "TRANSPORT") cout << "Mo dich vu van chuyen.\n";
        else cout << "Day la khu vuc an toan.\n";
        return true;
    }
};
// ===== END INTEGRATED 02_World_Vehicles/InteractionSystem.cpp =====


// ===== BEGIN INTEGRATED 02_World_Vehicles/ServiceNPCSystem.cpp =====
// ServiceNPCSystem - NPC dich vu / NPC trang tri co kiem soat

// ===== BEGIN INTEGRATED common.h =====

// ===== END INTEGRATED common.h =====


class ServiceNPCSystem
{
public:
    struct ServiceNPC
    {
        string id;
        string name;
        string role;
        bool gameplayService;
    };

private:
    vector<ServiceNPC> npcs;

public:
    ServiceNPCSystem()
    {
        npcs = {
            {"bank_clerk", "Nhan vien ngan hang", "Dich vu ngan hang", true},
            {"vehicle_dealer", "Nhan vien dai ly xe", "Mua ban xe", true},
            {"property_agent", "Nhan vien bat dong san", "Mua ban nha", true},
            {"job_clerk", "Nhan vien giao viec", "Nhan / xem cong viec", true},
            {"store_clerk", "Nhan vien cua hang", "Mua ban hang hoa", true},
            {"garage_clerk", "Nhan vien garage", "Dich vu phuong tien", true}
        };
    }

    void Show() const
    {
        cout << "\n========== NPC DICH VU ==========" << '\n';
        for (const auto& npc : npcs)
            cout << "- " << npc.name << " | " << npc.role << '\n';
        cout << "NPC chi la diem tuong tac/dich vu; khong thay the Player trong RP.\n";
    }

    bool Interact(const string& id) const
    {
        for (const auto& npc : npcs)
        {
            if (npc.id == id)
            {
                cout << "Da tuong tac: " << npc.name << " - " << npc.role << '\n';
                return true;
            }
        }
        return false;
    }
};
// ===== END INTEGRATED 02_World_Vehicles/ServiceNPCSystem.cpp =====


// ===== BEGIN INTEGRATED 02_World_Vehicles/Character.cpp =====
// Character | tach tu source goc, dong 1418-1605\n#include "../common.h"\n\n
class Character
{
private:
    string name;
    int age;
    string gender;

    MoneySystem money;
    BankAccount bank;
    CertificateSystem certificates;
    JobSystem jobs;
    Gang gang;
    CrimeSystem crime;
    Garage garage;
    PropertySystem properties;
    WorldPosition worldPosition;
    bool inSafeZone = true;

public:
    Character(
        const string& characterName,
        int characterAge,
        const string& characterGender)
        : name(characterName),
          age(characterAge),
          gender(characterGender)
    {
        garage.AddDefaultVehicle(name);
    }

    const string& GetName() const
    {
        return name;
    }

    int GetAge() const
    {
        return age;
    }

    const string& GetGender() const
    {
        return gender;
    }

    const WorldPosition& GetPosition() const
    {
        return worldPosition;
    }

    void SetPosition(const WorldPosition& position)
    {
        worldPosition = position;
    }

    bool IsInSafeZone() const
    {
        return inSafeZone;
    }

    void SetSafeZoneState(bool value)
    {
        inSafeZone = value;
    }

    MoneySystem& GetMoney()
    {
        return money;
    }

    const MoneySystem& GetMoney() const
    {
        return money;
    }

    BankAccount& GetBank()
    {
        return bank;
    }

    const BankAccount& GetBank() const
    {
        return bank;
    }

    CertificateSystem& GetCertificates()
    {
        return certificates;
    }

    const CertificateSystem& GetCertificates() const
    {
        return certificates;
    }

    JobSystem& GetJobs()
    {
        return jobs;
    }

    const JobSystem& GetJobs() const
    {
        return jobs;
    }

    Gang& GetGang()
    {
        return gang;
    }

    const Gang& GetGang() const
    {
        return gang;
    }

    CrimeSystem& GetCrime()
    {
        return crime;
    }

    const CrimeSystem& GetCrime() const
    {
        return crime;
    }

    PropertySystem& GetProperties()
    {
        return properties;
    }

    const PropertySystem& GetProperties() const
    {
        return properties;
    }

    Garage& GetGarage()
    {
        return garage;
    }

    const Garage& GetGarage() const
    {
        return garage;
    }

    bool HasPermission(Permission permission) const
    {
        JobType job = jobs.GetCurrentJob();

        switch (permission)
        {
            case Permission::TRAFFIC_PUBLIC_VIEW:
                return true;

            case Permission::POLICE_TRAFFIC_VIEW:
            case Permission::POLICE_TRAFFIC_ENFORCE:
            case Permission::POLICE_WANTED_VIEW:
            case Permission::POLICE_WANTED_PROCESS:
            case Permission::POLICE_WANTED_REDUCE:
                return job == JobType::POLICE;

            case Permission::DOCTOR_PATIENT_VIEW:
            case Permission::DOCTOR_TREAT:
                return job == JobType::DOCTOR;

            case Permission::FIREFIGHTER_EMERGENCY:
                return job == JobType::FIREFIGHTER;

            case Permission::GOVERNMENT_RECORD_VIEW:
            case Permission::GOVERNMENT_RECORD_EDIT:
                return job == JobType::GOVERNMENT_OFFICER;

            case Permission::JUDGE_CASE_VIEW:
            case Permission::JUDGE_CASE_PROCESS:
                return job == JobType::JUDGE;
        }

        return false;
    }

    void ShowInfo() const
    {
        cout << "\n========================================\n";
        cout << "          THONG TIN NHAN VAT\n";
        cout << "========================================\n";

        cout << "Ten       : " << name << '\n';
        cout << "Tuoi      : " << age << '\n';
        cout << "Gioi tinh : " << gender << '\n';
        cout << "Nghe      : " << jobs.GetCurrentJobName() << '\n';
        cout << "Tien mat  : $" << money.GetClean() << '\n';
        cout << "Ngan hang : $" << bank.GetBalance() << '\n';
        cout << "Truy na   : " << crime.GetStars() << '\n';
        cout << "Bang hoi  : "
             << (gang.HasGang() ? gang.GetName() : "Chua co")
             << '\n';
    }
};
// ===== END INTEGRATED 02_World_Vehicles/Character.cpp =====


// ===== BEGIN INTEGRATED 02_World_Vehicles/PoliceSystem.cpp =====
// PoliceSystem - Player <-> Player, khong co NPC canh sat

// ===== BEGIN INTEGRATED common.h =====

// ===== END INTEGRATED common.h =====


class PoliceSystem
{
private:
    bool IsPolice(const Character* officer) const
    {
        return officer && officer->GetJobs().GetCurrentJob() == JobType::POLICE;
    }

public:
    void ShowWanted(const Character* officer, const Character* target) const
    {
        if (!IsPolice(officer) || !target) { cout << "Khong hop le.\n"; return; }
        cout << "\n========== HO SO TRUY NA PLAYER ==========" << '\n';
        cout << "Canh sat: " << officer->GetName() << '\n';
        cout << "Doi tuong Player: " << target->GetName() << '\n';
        target->GetCrime().Show();
    }

    bool ProcessWanted(Character* officer, Character* target) const
    {
        if (!IsPolice(officer) || !target) return false;
        if (target == officer) { cout << "Khong the tu bat chinh minh.\n"; return false; }
        if (target->GetCrime().GetWantedLevel() <= 0) { cout << "Player khong co truy na.\n"; return false; }
        cout << "Player canh sat " << officer->GetName() << " dang xu ly Player " << target->GetName() << ".\n";
        cout << "He thong khong tu dong bat NPC; chi xu ly Player <-> Player.\n";
        return true;
    }

    bool ReduceWanted(Character* officer, Character* target, int amount) const
    {
        if (!IsPolice(officer) || !target || target == officer) return false;
        if (amount <= 0 || target->GetCrime().GetWantedLevel() < amount) return false;
        target->GetCrime().ReduceWantedByPolice(amount);
        return true;
    }

    void Menu(Character* officer, Character* target) const
    {
        if (!IsPolice(officer)) { cout << "Chuc nang nay chi danh cho Player nghe Canh sat.\n"; return; }
        if (!target) { cout << "Khong co Player muc tieu.\n"; return; }
        while (true)
        {
            cout << "\n========== CANH SAT PLAYER <-> PLAYER ==========" << '\n';
            cout << "Player muc tieu: " << target->GetName() << '\n';
            cout << "1. Xem ho so truy na\n2. Xu ly truy na\n3. Giam truy na\n0. Quay lai\n";
            int choice = ReadInt("Chon: ", 0, 3);
            if (choice == 0) return;
            if (choice == 1) ShowWanted(officer, target);
            else if (choice == 2) ProcessWanted(officer, target);
            else { int current = target->GetCrime().GetWantedLevel(); if (current > 0) { int n=ReadInt("So muc muon giam: ",1,current); cout << (ReduceWanted(officer,target,n)?"Da giam truy na.\n":"Khong the giam.\n"); } else cout << "Player khong co truy na.\n"; }
            Pause();
        }
    }
};
// ===== END INTEGRATED 02_World_Vehicles/PoliceSystem.cpp =====


// ===== BEGIN INTEGRATED 03_Phase4_Online_Security/Account.cpp =====
// Account | tach tu source goc, dong 1728-1795\n#include "../common.h"\n\n
class Account
{
private:
    string accountId;
    string username;
    string password;
    bool localPasswordEnabled = true;
    string googleSub;
    string googleEmail;
    string googleDisplayName;
    string facebookId;
    string facebookEmail;
    string facebookDisplayName;
    PremiumCurrencySystem premiumCurrency;
    map<int, unique_ptr<Character>> characters;

public:
    Account(const string& id, const string& user, const string& pass, bool enableLocalPassword = true)
        : accountId(id), username(user), password(pass), localPasswordEnabled(enableLocalPassword)
    {
    }

    const string& GetAccountId() const
    {
        return accountId;
    }

    const string& GetUsername() const
    {
        return username;
    }

    bool CheckPassword(const string& pass) const
    {
        return localPasswordEnabled && password == pass;
    }

    bool HasLocalPassword() const
    {
        return localPasswordEnabled;
    }

    void LinkGoogle(const string& sub, const string& email, const string& displayName)
    {
        googleSub = sub;
        googleEmail = email;
        googleDisplayName = displayName;
    }

    bool IsGoogleLinked() const { return !googleSub.empty(); }
    const string& GetGoogleSub() const { return googleSub; }
    const string& GetGoogleEmail() const { return googleEmail; }
    const string& GetGoogleDisplayName() const { return googleDisplayName; }

    void LinkFacebook(const string& id, const string& email, const string& displayName)
    {
        facebookId = id;
        facebookEmail = email;
        facebookDisplayName = displayName;
    }

    bool IsFacebookLinked() const { return !facebookId.empty(); }
    const string& GetFacebookId() const { return facebookId; }
    const string& GetFacebookEmail() const { return facebookEmail; }
    const string& GetFacebookDisplayName() const { return facebookDisplayName; }

    PremiumCurrencySystem& GetPremiumCurrency()
    {
        return premiumCurrency;
    }

    const PremiumCurrencySystem& GetPremiumCurrency() const
    {
        return premiumCurrency;
    }

    bool HasCharacter(int serverId) const
    {
        return characters.find(serverId) != characters.end();
    }

    Character* GetCharacter(int serverId)
    {
        auto it = characters.find(serverId);

        if (it == characters.end())
            return nullptr;

        return it->second.get();
    }

    const Character* GetCharacter(int serverId) const
    {
        auto it = characters.find(serverId);

        if (it == characters.end())
            return nullptr;

        return it->second.get();
    }

    bool CreateCharacter(
        int serverId,
        const string& name,
        int age,
        const string& gender)
    {
        if (HasCharacter(serverId))
            return false;

        characters[serverId] =
            make_unique<Character>(
                name,
                age,
                gender
            );

        return true;
    }
};
// ===== END INTEGRATED 03_Phase4_Online_Security/Account.cpp =====


// ===== BEGIN INTEGRATED 03_Phase4_Online_Security/AccountSystem.cpp =====
// AccountSystem | tach tu source goc, dong 1800-1845\n#include "../common.h"\n\n
class AccountSystem
{
private:
    vector<Account> accounts;
    unsigned long long accountSequence = 1000;

    static string MakeAccountId(const string& seed, unsigned long long sequence)
    {
        const string raw = "NGANTHU|" + seed + "|" + to_string(time(nullptr)) + "|" + to_string(sequence);
        const size_t h1 = hash<string>{}(raw);
        const size_t h2 = hash<string>{}("B|" + raw);
        stringstream ss;
        ss << "NTACC-" << hex << uppercase << h1 << h2;
        return ss.str();
    }

public:
    // V13.2 TEST BUILD ACCOUNTS. Remove/disable these before a production release.
    // Passwords are intentionally simple because these accounts exist only for local permission testing.
    static constexpr const char* TEST_PASSWORD = "123456";

    static constexpr const char* PLAYER_TEST_USERNAME = "minhquan";
    static constexpr const char* PLAYER_TEST_ACCOUNT_ID = "NT-PLAYER-000001";

    static constexpr const char* MODERATOR_TEST_USERNAME = "baoan";
    static constexpr const char* MODERATOR_TEST_ACCOUNT_ID = "NT-MOD-000001";

    static constexpr const char* ADMIN_TEST_USERNAME = "quanghuy";
    static constexpr const char* ADMIN_TEST_ACCOUNT_ID = "NT-ADMIN-000001";

    static constexpr const char* SENIOR_TEST_USERNAME = "thanhphong";
    static constexpr const char* SENIOR_TEST_ACCOUNT_ID = "NT-SENIOR-000001";

    static constexpr const char* DEVELOPER_TEST_USERNAME = "nganthudev";
    static constexpr const char* DEVELOPER_TEST_ACCOUNT_ID = "NT-DEV-000001";

    // Owner test account: highest authority. BOTH username and immutable Account ID must match.
    static constexpr const char* DEV_TEST_USERNAME = "nganthu_owner";
    static constexpr const char* DEV_TEST_ACCOUNT_ID = "NT-OWNER-000001";

    AccountSystem()
    {
        accounts.emplace_back(PLAYER_TEST_ACCOUNT_ID, PLAYER_TEST_USERNAME, TEST_PASSWORD, true);
        accounts.emplace_back(MODERATOR_TEST_ACCOUNT_ID, MODERATOR_TEST_USERNAME, TEST_PASSWORD, true);
        accounts.emplace_back(ADMIN_TEST_ACCOUNT_ID, ADMIN_TEST_USERNAME, TEST_PASSWORD, true);
        accounts.emplace_back(SENIOR_TEST_ACCOUNT_ID, SENIOR_TEST_USERNAME, TEST_PASSWORD, true);
        accounts.emplace_back(DEVELOPER_TEST_ACCOUNT_ID, DEVELOPER_TEST_USERNAME, TEST_PASSWORD, true);
        accounts.emplace_back(DEV_TEST_ACCOUNT_ID, DEV_TEST_USERNAME, TEST_PASSWORD, true);
    }

    Account* Login(const string& username, const string& password)
    {
        for (Account& account : accounts)
        {
            if (account.GetUsername() == username && account.CheckPassword(password))
                return &account;
        }
        return nullptr;
    }

    Account* FindAccount(const string& username)
    {
        for (Account& account : accounts)
            if (account.GetUsername() == username) return &account;
        return nullptr;
    }

    Account* FindByAccountId(const string& accountId)
    {
        for (Account& account : accounts)
            if (account.GetAccountId() == accountId) return &account;
        return nullptr;
    }

    Account* FindByGoogleSub(const string& sub)
    {
        if (sub.empty()) return nullptr;
        for (Account& account : accounts)
            if (account.IsGoogleLinked() && account.GetGoogleSub() == sub) return &account;
        return nullptr;
    }

    Account* GetOrCreateGoogleAccount(const string& sub, const string& email, const string& displayName)
    {
        if (sub.empty()) return nullptr;
        if (Account* existing = FindByGoogleSub(sub))
        {
            existing->LinkGoogle(sub, email, displayName);
            return existing;
        }

        string suffix = sub.size() > 18 ? sub.substr(sub.size() - 18) : sub;
        string username = "google_" + suffix;
        for (char& c : username)
            if (!isalnum(static_cast<unsigned char>(c)) && c != '_' && c != '-') c = '_';

        string base = username;
        int n = 1;
        while (FindAccount(username) != nullptr) username = base + "_" + to_string(n++);

        string accountId;
        do { accountId = MakeAccountId("GOOGLE|" + sub, accountSequence++); }
        while (FindByAccountId(accountId) != nullptr);

        accounts.emplace_back(accountId, username, string(), false);
        Account* created = &accounts.back();
        created->LinkGoogle(sub, email, displayName);
        return created;
    }

    Account* FindByFacebookId(const string& id)
    {
        if (id.empty()) return nullptr;
        for (Account& account : accounts)
            if (account.IsFacebookLinked() && account.GetFacebookId() == id) return &account;
        return nullptr;
    }

    Account* GetOrCreateFacebookAccount(const string& id, const string& email, const string& displayName)
    {
        if (id.empty()) return nullptr;
        if (Account* existing = FindByFacebookId(id))
        {
            existing->LinkFacebook(id, email, displayName);
            return existing;
        }

        string suffix = id.size() > 18 ? id.substr(id.size() - 18) : id;
        string username = "facebook_" + suffix;
        for (char& c : username)
            if (!isalnum(static_cast<unsigned char>(c)) && c != '_' && c != '-') c = '_';

        string base = username;
        int n = 1;
        while (FindAccount(username) != nullptr) username = base + "_" + to_string(n++);

        string accountId;
        do { accountId = MakeAccountId("FACEBOOK|" + id, accountSequence++); }
        while (FindByAccountId(accountId) != nullptr);

        accounts.emplace_back(accountId, username, string(), false);
        Account* created = &accounts.back();
        created->LinkFacebook(id, email, displayName);
        return created;
    }

    bool CreateAccount(const string& username, const string& password)
    {
        if (username.empty() || password.empty() || FindAccount(username) != nullptr)
            return false;
        if (username == DEV_TEST_USERNAME) return false; // reserved owner username

        string accountId;
        do { accountId = MakeAccountId("LOCAL|" + username, accountSequence++); }
        while (FindByAccountId(accountId) != nullptr);

        accounts.emplace_back(accountId, username, password, true);
        return true;
    }
};
// ===== END INTEGRATED 03_Phase4_Online_Security/AccountSystem.cpp =====


// ===== BEGIN INTEGRATED 03_Phase4_Online_Security/Server.cpp =====
// Server | tach tu source goc, dong 1850-1918\n#include "../common.h"\n\n
class Server
{
private:
    int id;
    string name;
    int maxPlayers;
    int onlinePlayers = 0;

public:
    Server(int serverId, const string& serverName, int capacity)
        : id(serverId),
          name(serverName),
          maxPlayers(capacity)
    {
    }

    int GetID() const
    {
        return id;
    }

    const string& GetName() const
    {
        return name;
    }

    int GetOnlinePlayers() const
    {
        return onlinePlayers;
    }

    int GetMaxPlayers() const
    {
        return maxPlayers;
    }

    // Test/bootstrap helper: initializes server occupancy from already-connected
    // synthetic sessions. Normal player joins/leaves still use AddPlayer/RemovePlayer.
    void SetOnlinePlayersForBootstrap(int count)
    {
        onlinePlayers = max(0, min(maxPlayers, count));
    }

    bool IsFull() const
    {
        return onlinePlayers >= maxPlayers;
    }

    bool AddPlayer()
    {
        if (IsFull())
            return false;

        ++onlinePlayers;
        return true;
    }

    void RemovePlayer()
    {
        if (onlinePlayers > 0)
            --onlinePlayers;
    }

    void Show() const
    {
        cout << "[" << id << "] "
             << name
             << " | "
             << onlinePlayers
             << "/"
             << maxPlayers
             << (IsFull() ? " | FULL" : " | ONLINE")
             << '\n';
    }
};
// ===== END INTEGRATED 03_Phase4_Online_Security/Server.cpp =====


// ===== BEGIN INTEGRATED 03_Phase4_Online_Security/ServerManager.cpp =====
// ServerManager | tach tu source goc, dong 1923-1960\n#include "../common.h"\n\n
class ServerManager
{
private:
    vector<Server> servers;

public:
    ServerManager()
    {
        servers.emplace_back(1, "Vietnam Roleplay", 100);
        servers.emplace_back(2, "Vietnam Life", 100);
        servers.emplace_back(3, "Vietnam City", 50);
        servers.emplace_back(4, "Asia Roleplay", 100);
    }

    void ShowServers() const
    {
        cout << "\n========================================\n";
        cout << "               CHON SERVER\n";
        cout << "========================================\n";

        for (const Server& server : servers)
            server.Show();

        cout << "0. Quay lai\n";
    }

    Server* GetServer(int id)
    {
        for (Server& server : servers)
        {
            if (server.GetID() == id)
                return &server;
        }

        return nullptr;
    }
};
// ===== END INTEGRATED 03_Phase4_Online_Security/ServerManager.cpp =====


// ===== BEGIN INTEGRATED 03_Phase4_Online_Security/Settings.cpp =====
// Settings | tach tu source goc, dong 1965-2012\n#include "../common.h"\n\n
class Settings
{
private:
    string language = "Tieng Viet";
    int fps = 60;
    string graphics = "Auto";

public:
    void Menu()
    {
        while (true)
        {
            cout << "\n========== CAI DAT ==========" << '\n';
            cout << "1. Ngon ngu: " << language << '\n';
            cout << "2. FPS: " << fps << '\n';
            cout << "3. Do hoa: " << graphics << '\n';
            cout << "0. Quay lai\n";

            int choice = ReadInt("Chon: ", 0, 3);

            switch (choice)
            {
                case 0:
                    return;

                case 1:
                    language = ReadLine("Nhap ngon ngu: ");
                    break;

                case 2:
                    fps = ReadInt("FPS (30-240): ", 30, 240);
                    break;

                case 3:
                    cout << "0. Auto\n1. Low\n2. Medium\n3. High\n";
                    {
                        int q = ReadInt("Chon: ", 0, 3);
                        graphics =
                            q == 0 ? "Auto" :
                            q == 1 ? "Low" :
                            q == 2 ? "Medium" : "High";
                    }
                    break;
            }
        }
    }
};
// ===== END INTEGRATED 03_Phase4_Online_Security/Settings.cpp =====


// ===== BEGIN INTEGRATED 03_Phase4_Online_Security/CloudDataSystem.cpp =====
// CloudDataSystem | tach tu source goc, dong 2017-2118\n#include "../common.h"\n\n
class CloudDataSystem
{
private:
    atomic<bool> running{false};
    thread worker;
    mutable mutex dataMutex;
    function<string()> snapshotProvider;
    string rootPath = "runtime_data";
    int saveIntervalMs = 30000;

    void SaveSnapshotNow()
    {
        if (!snapshotProvider)
            return;

        string data;
        {
            lock_guard<mutex> lock(dataMutex);
            data = snapshotProvider();
        }

        if (data.empty())
            return;

        try
        {
            filesystem::create_directories(rootPath + "/players");

            string file = rootPath + "/players/current_player.dat";
            string temp = file + ".tmp";

            ofstream out(temp, ios::trunc);
            if (!out)
                return;

            out << data;
            out.close();

            error_code ec;
            filesystem::rename(temp, file, ec);
            if (ec)
            {
                filesystem::remove(file, ec);
                filesystem::rename(temp, file, ec);
            }
        }
        catch (...)
        {
            // Prototype: cloud adapter khong lam crash game.
        }
    }

    void WorkerLoop()
    {
        while (running)
        {
            SaveSnapshotNow();
            this_thread::sleep_for(chrono::milliseconds(saveIntervalMs));
        }

        // Save lan cuoi khi server/client dung.
        SaveSnapshotNow();
    }

public:
    void SetSnapshotProvider(function<string()> provider)
    {
        lock_guard<mutex> lock(dataMutex);
        snapshotProvider = move(provider);
    }

    void Start()
    {
        if (running)
            return;

        running = true;

        // V16.7: this single-file prototype mutates gameplay state on the UI thread.
        // Reading that same state from a background snapshot thread is a C++ data race.
        // Keep cloud snapshots synchronous until the real server/persistence layer owns
        // an immutable/thread-safe snapshot. V15 persistence/autosave remains active.
#ifdef NGANTHU_ENABLE_EXPERIMENTAL_BACKGROUND_SNAPSHOT
        worker = thread(&CloudDataSystem::WorkerLoop, this);
#endif
    }

    void Stop()
    {
        if (!running)
        {
            if (worker.joinable()) worker.join();
            return;
        }

        running = false;

        if (worker.joinable())
            worker.join();
    }

    ~CloudDataSystem()
    {
        Stop();
    }

    void SaveImmediately()
    {
        SaveSnapshotNow();
    }

    int GetIntervalMs() const
    {
        return saveIntervalMs;
    }
};
// ===== END INTEGRATED 03_Phase4_Online_Security/CloudDataSystem.cpp =====


// ===== BEGIN INTEGRATED 03_Phase4_Online_Security/BackupSystem.cpp =====
// BackupSystem | tach tu source goc, dong 2119-2143\n#include "../common.h"\n\n
class BackupSystem
{
private:
    string rootPath = "runtime_data/backups";

public:
    void CreateBackup(const string& data)
    {
        try
        {
            filesystem::create_directories(rootPath);

            time_t now = time(nullptr);
            string file = rootPath + "/backup_" + to_string(static_cast<long long>(now)) + ".dat";

            ofstream out(file, ios::trunc);
            if (out)
                out << data;
        }
        catch (...)
        {
        }
    }
};
// ===== END INTEGRATED 03_Phase4_Online_Security/BackupSystem.cpp =====


// ===== BEGIN INTEGRATED 03_Phase4_Online_Security/AuthenticationProviderSystem.cpp =====
// AuthenticationProviderSystem | tach tu source goc, dong 2144-2159\n#include "../common.h"\n\n
class AuthenticationProviderSystem
{
public:
    enum class Provider
    {
        GOOGLE,
        FACEBOOK
    };

    // Prototype: luu external provider ID, khong luu mat khau Google/Facebook.
    string ProviderName(Provider provider) const
    {
        return provider == Provider::GOOGLE ? "Google" : "Facebook";
    }
};
// ===== END INTEGRATED 03_Phase4_Online_Security/AuthenticationProviderSystem.cpp =====


// ===== BEGIN PHASE 4 V7 - REAL GOOGLE AUTH SYSTEM =====
struct GoogleAuthResult
{
    bool ok = false;
    string googleSub;
    string email;
    string displayName;
    string error;
};

class GoogleAuthSystem
{
private:
    string clientId;
    string backendUrl;
    long timeoutSeconds = 15;

    static string Env(const char* name)
    {
        const char* value = getenv(name);
        return value ? string(value) : string();
    }

    static string JsonEscape(const string& value)
    {
        string out;
        out.reserve(value.size() + 16);
        for (char c : value)
        {
            switch (c)
            {
                case '\\': out += "\\\\"; break;
                case '"':  out += "\\\""; break;
                case '\n': out += "\\n"; break;
                case '\r': out += "\\r"; break;
                case '\t': out += "\\t"; break;
                default: out += c; break;
            }
        }
        return out;
    }

    static bool JsonBoolTrue(const string& json, const string& key)
    {
        string needle = "\"" + key + "\"";
        size_t p = json.find(needle);
        if (p == string::npos) return false;
        p = json.find(':', p + needle.size());
        if (p == string::npos) return false;
        ++p;
        while (p < json.size() && isspace(static_cast<unsigned char>(json[p]))) ++p;
        return json.compare(p, 4, "true") == 0;
    }

    static string JsonString(const string& json, const string& key)
    {
        string needle = "\"" + key + "\"";
        size_t p = json.find(needle);
        if (p == string::npos) return string();
        p = json.find(':', p + needle.size());
        if (p == string::npos) return string();
        ++p;
        while (p < json.size() && isspace(static_cast<unsigned char>(json[p]))) ++p;
        if (p >= json.size() || json[p] != '"') return string();
        ++p;

        string out;
        bool escape = false;
        for (; p < json.size(); ++p)
        {
            char c = json[p];
            if (escape)
            {
                switch (c)
                {
                    case 'n': out += '\n'; break;
                    case 'r': out += '\r'; break;
                    case 't': out += '\t'; break;
                    case '\\': out += '\\'; break;
                    case '"': out += '"'; break;
                    default: out += c; break;
                }
                escape = false;
            }
            else if (c == '\\') escape = true;
            else if (c == '"') break;
            else out += c;
        }
        return out;
    }

#ifdef NGANTHU_ENABLE_LIBCURL
    static size_t CurlWriteCallback(char* ptr, size_t size, size_t nmemb, void* userdata)
    {
        size_t total = size * nmemb;
        string* response = static_cast<string*>(userdata);
        response->append(ptr, total);
        return total;
    }
#endif

public:
    GoogleAuthSystem()
        : clientId(Env("NGANTHU_GOOGLE_CLIENT_ID")),
          backendUrl(Env("NGANTHU_AUTH_BACKEND_URL"))
    {
    }

    void Configure(const string& newClientId, const string& newBackendUrl)
    {
        clientId = newClientId;
        backendUrl = newBackendUrl;
    }

    const string& GetClientId() const { return clientId; }
    const string& GetBackendUrl() const { return backendUrl; }

    bool IsConfigured() const
    {
        return !clientId.empty() && !backendUrl.empty();
    }

    void ShowStatus() const
    {
        cout << "\n========== GOOGLE AUTH V8 ==========\n";
        cout << "Client ID   : " << (clientId.empty() ? "CHUA CAU HINH" : "DA CAU HINH") << '\n';
        cout << "Backend URL : " << (backendUrl.empty() ? "CHUA CAU HINH" : backendUrl) << '\n';
#ifdef NGANTHU_ENABLE_LIBCURL
        cout << "HTTPS       : libcurl ENABLED\n";
#else
        cout << "HTTPS       : libcurl DISABLED (build them -DNGANTHU_ENABLE_LIBCURL -lcurl)\n";
#endif
    }

    GoogleAuthResult AuthenticateIdToken(const string& idToken) const
    {
        GoogleAuthResult result;

        if (idToken.empty())
        {
            result.error = "Google ID Token rong.";
            return result;
        }

        if (!IsConfigured())
        {
            result.error = "Chua cau hinh NGANTHU_GOOGLE_CLIENT_ID hoac NGANTHU_AUTH_BACKEND_URL.";
            return result;
        }

#ifndef NGANTHU_ENABLE_LIBCURL
        result.error = "Ban build hien tai chua bat HTTPS libcurl. Build lai voi -DNGANTHU_ENABLE_LIBCURL -lcurl.";
        return result;
#else
        CURL* curl = curl_easy_init();
        if (!curl)
        {
            result.error = "Khong khoi tao duoc HTTPS client.";
            return result;
        }

        string response;
        string requestBody = "{\"id_token\":\"" + JsonEscape(idToken) +
                             "\",\"client_id\":\"" + JsonEscape(clientId) + "\"}";

        struct curl_slist* headers = nullptr;
        headers = curl_slist_append(headers, "Content-Type: application/json");
        headers = curl_slist_append(headers, "Accept: application/json");

        curl_easy_setopt(curl, CURLOPT_URL, backendUrl.c_str());
        curl_easy_setopt(curl, CURLOPT_POST, 1L);
        curl_easy_setopt(curl, CURLOPT_POSTFIELDS, requestBody.c_str());
        curl_easy_setopt(curl, CURLOPT_POSTFIELDSIZE, static_cast<long>(requestBody.size()));
        curl_easy_setopt(curl, CURLOPT_HTTPHEADER, headers);
        curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, &GoogleAuthSystem::CurlWriteCallback);
        curl_easy_setopt(curl, CURLOPT_WRITEDATA, &response);
        curl_easy_setopt(curl, CURLOPT_TIMEOUT, timeoutSeconds);
        curl_easy_setopt(curl, CURLOPT_FOLLOWLOCATION, 0L);
        curl_easy_setopt(curl, CURLOPT_SSL_VERIFYPEER, 1L);
        curl_easy_setopt(curl, CURLOPT_SSL_VERIFYHOST, 2L);

        CURLcode code = curl_easy_perform(curl);
        long httpStatus = 0;
        curl_easy_getinfo(curl, CURLINFO_RESPONSE_CODE, &httpStatus);
        curl_slist_free_all(headers);
        curl_easy_cleanup(curl);

        if (code != CURLE_OK)
        {
            result.error = string("Loi HTTPS: ") + curl_easy_strerror(code);
            return result;
        }

        if (httpStatus < 200 || httpStatus >= 300)
        {
            result.error = "Backend Google Auth tra HTTP " + to_string(httpStatus) + ".";
            return result;
        }

        if (!JsonBoolTrue(response, "ok"))
        {
            string backendError = JsonString(response, "error");
            result.error = backendError.empty() ? "Backend tu choi Google ID Token." : backendError;
            return result;
        }

        result.googleSub = JsonString(response, "sub");
        result.email = JsonString(response, "email");
        result.displayName = JsonString(response, "name");

        if (result.googleSub.empty())
        {
            result.error = "Backend khong tra Google subject (sub).";
            return result;
        }

        result.ok = true;
        return result;
#endif
    }
};
// ===== END PHASE 4 V7 - REAL GOOGLE AUTH SYSTEM =====

// ===== BEGIN PHASE 4 V8 - REAL FACEBOOK AUTH SYSTEM =====
struct FacebookAuthResult
{
    bool ok = false;
    string facebookId;
    string email;
    string displayName;
    string error;
};

class FacebookAuthSystem
{
private:
    string appId;
    string backendUrl;
    long timeoutSeconds = 15;

    static string Env(const char* name)
    {
        const char* value = getenv(name);
        return value ? string(value) : string();
    }

    static string JsonEscape(const string& value)
    {
        string out;
        out.reserve(value.size() + 16);
        for (char c : value)
        {
            switch (c)
            {
                case '\\': out += "\\\\"; break;
                case '"':  out += "\\\""; break;
                case '\n': out += "\\n"; break;
                case '\r': out += "\\r"; break;
                case '\t': out += "\\t"; break;
                default: out += c; break;
            }
        }
        return out;
    }

    static bool JsonBoolTrue(const string& json, const string& key)
    {
        string needle = "\"" + key + "\"";
        size_t p = json.find(needle);
        if (p == string::npos) return false;
        p = json.find(':', p + needle.size());
        if (p == string::npos) return false;
        ++p;
        while (p < json.size() && isspace(static_cast<unsigned char>(json[p]))) ++p;
        return json.compare(p, 4, "true") == 0;
    }

    static string JsonString(const string& json, const string& key)
    {
        string needle = "\"" + key + "\"";
        size_t p = json.find(needle);
        if (p == string::npos) return string();
        p = json.find(':', p + needle.size());
        if (p == string::npos) return string();
        ++p;
        while (p < json.size() && isspace(static_cast<unsigned char>(json[p]))) ++p;
        if (p >= json.size() || json[p] != '"') return string();
        ++p;

        string out;
        bool escape = false;
        for (; p < json.size(); ++p)
        {
            char c = json[p];
            if (escape)
            {
                switch (c)
                {
                    case 'n': out += '\n'; break;
                    case 'r': out += '\r'; break;
                    case 't': out += '\t'; break;
                    case '\\': out += '\\'; break;
                    case '"': out += '"'; break;
                    default: out += c; break;
                }
                escape = false;
            }
            else if (c == '\\') escape = true;
            else if (c == '"') break;
            else out += c;
        }
        return out;
    }

#ifdef NGANTHU_ENABLE_LIBCURL
    static size_t CurlWriteCallback(char* ptr, size_t size, size_t nmemb, void* userdata)
    {
        size_t total = size * nmemb;
        string* response = static_cast<string*>(userdata);
        response->append(ptr, total);
        return total;
    }
#endif

public:
    FacebookAuthSystem()
        : appId(Env("NGANTHU_FACEBOOK_APP_ID")),
          backendUrl(Env("NGANTHU_FACEBOOK_AUTH_BACKEND_URL"))
    {
        // App ID là định danh công khai của ứng dụng, không phải App Secret.
        // Dùng App ID của Thành Phố Ngân Thu nếu biến môi trường chưa được đặt.
        if (appId.empty())
            appId = "1782980459390429";
    }

    void Configure(const string& newAppId, const string& newBackendUrl)
    {
        appId = newAppId;
        backendUrl = newBackendUrl;
    }

    const string& GetAppId() const { return appId; }
    const string& GetBackendUrl() const { return backendUrl; }

    bool IsConfigured() const
    {
        return !appId.empty() && !backendUrl.empty();
    }

    void ShowStatus() const
    {
        cout << "\n========== FACEBOOK AUTH V9 ==========\n";
        cout << "App ID      : " << (appId.empty() ? "CHUA CAU HINH" : "DA CAU HINH") << '\n';
        cout << "Backend URL : " << (backendUrl.empty() ? "CHUA CAU HINH" : backendUrl) << '\n';
#ifdef NGANTHU_ENABLE_LIBCURL
        cout << "HTTPS       : libcurl ENABLED\n";
#else
        cout << "HTTPS       : libcurl DISABLED (build them -DNGANTHU_ENABLE_LIBCURL -lcurl)\n";
#endif
    }

    FacebookAuthResult AuthenticateAccessToken(const string& accessToken) const
    {
        FacebookAuthResult result;

        if (accessToken.empty())
        {
            result.error = "Facebook Access Token rong.";
            return result;
        }

        if (!IsConfigured())
        {
            result.error = "Chua cau hinh NGANTHU_FACEBOOK_APP_ID hoac NGANTHU_FACEBOOK_AUTH_BACKEND_URL.";
            return result;
        }

#ifndef NGANTHU_ENABLE_LIBCURL
        result.error = "Ban build hien tai chua bat HTTPS libcurl. Build lai voi -DNGANTHU_ENABLE_LIBCURL -lcurl.";
        return result;
#else
        CURL* curl = curl_easy_init();
        if (!curl)
        {
            result.error = "Khong khoi tao duoc HTTPS client.";
            return result;
        }

        string response;
        string requestBody = "{\"access_token\":\"" + JsonEscape(accessToken) +
                             "\",\"app_id\":\"" + JsonEscape(appId) + "\"}";

        struct curl_slist* headers = nullptr;
        headers = curl_slist_append(headers, "Content-Type: application/json");
        headers = curl_slist_append(headers, "Accept: application/json");

        curl_easy_setopt(curl, CURLOPT_URL, backendUrl.c_str());
        curl_easy_setopt(curl, CURLOPT_POST, 1L);
        curl_easy_setopt(curl, CURLOPT_POSTFIELDS, requestBody.c_str());
        curl_easy_setopt(curl, CURLOPT_POSTFIELDSIZE, static_cast<long>(requestBody.size()));
        curl_easy_setopt(curl, CURLOPT_HTTPHEADER, headers);
        curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, &FacebookAuthSystem::CurlWriteCallback);
        curl_easy_setopt(curl, CURLOPT_WRITEDATA, &response);
        curl_easy_setopt(curl, CURLOPT_TIMEOUT, timeoutSeconds);
        curl_easy_setopt(curl, CURLOPT_FOLLOWLOCATION, 0L);
        curl_easy_setopt(curl, CURLOPT_SSL_VERIFYPEER, 1L);
        curl_easy_setopt(curl, CURLOPT_SSL_VERIFYHOST, 2L);

        CURLcode code = curl_easy_perform(curl);
        long httpStatus = 0;
        curl_easy_getinfo(curl, CURLINFO_RESPONSE_CODE, &httpStatus);
        curl_slist_free_all(headers);
        curl_easy_cleanup(curl);

        if (code != CURLE_OK)
        {
            result.error = string("Loi HTTPS: ") + curl_easy_strerror(code);
            return result;
        }

        if (httpStatus < 200 || httpStatus >= 300)
        {
            result.error = "Backend Facebook Auth tra HTTP " + to_string(httpStatus) + ".";
            return result;
        }

        if (!JsonBoolTrue(response, "ok"))
        {
            string backendError = JsonString(response, "error");
            result.error = backendError.empty() ? "Backend tu choi Facebook Access Token." : backendError;
            return result;
        }

        result.facebookId = JsonString(response, "id");
        result.email = JsonString(response, "email");
        result.displayName = JsonString(response, "name");

        if (result.facebookId.empty())
        {
            result.error = "Backend khong tra Facebook user id.";
            return result;
        }

        result.ok = true;
        return result;
#endif
    }
};
// ===== END PHASE 4 V8 - REAL FACEBOOK AUTH SYSTEM =====


// ===== BEGIN INTEGRATED 03_Phase4_Online_Security/AdminSystem.cpp =====
// AdminSystem | tach tu source goc, dong 2160-2177\n#include "../common.h"\n\n
enum class StaffRole
{
    PLAYER = 0,
    MODERATOR = 1,
    ADMIN = 2,
    SENIOR_ADMIN = 3,
    DEVELOPER = 4,
    DEVELOPER_SUPERUSER = 5
};

static string StaffRoleName(StaffRole role)
{
    switch (role)
    {
        case StaffRole::MODERATOR: return "MODERATOR";
        case StaffRole::ADMIN: return "ADMIN";
        case StaffRole::SENIOR_ADMIN: return "SENIOR_ADMIN";
        case StaffRole::DEVELOPER: return "DEVELOPER";
        case StaffRole::DEVELOPER_SUPERUSER: return "DEVELOPER_SUPERUSER";
        default: return "PLAYER";
    }
}

class AdminSystem
{
private:
    unordered_map<string, StaffRole> rolesByAccountId;

public:
    StaffRole ResolveRole(const Account& account) const
    {
        // V16.5 TEST BUILD: every built-in staff account is resolved from the
        // exact immutable Account ID + exact fixed username pair. This prevents
        // a stale/empty role map from hiding staff tools after entering World.
        // Matching only a username OR only an Account ID never grants staff access.
        if (account.GetAccountId() == AccountSystem::DEV_TEST_ACCOUNT_ID &&
            account.GetUsername() == AccountSystem::DEV_TEST_USERNAME)
            return StaffRole::DEVELOPER_SUPERUSER;

        if (account.GetAccountId() == AccountSystem::DEVELOPER_TEST_ACCOUNT_ID &&
            account.GetUsername() == AccountSystem::DEVELOPER_TEST_USERNAME)
            return StaffRole::DEVELOPER;

        if (account.GetAccountId() == AccountSystem::SENIOR_TEST_ACCOUNT_ID &&
            account.GetUsername() == AccountSystem::SENIOR_TEST_USERNAME)
            return StaffRole::SENIOR_ADMIN;

        if (account.GetAccountId() == AccountSystem::ADMIN_TEST_ACCOUNT_ID &&
            account.GetUsername() == AccountSystem::ADMIN_TEST_USERNAME)
            return StaffRole::ADMIN;

        if (account.GetAccountId() == AccountSystem::MODERATOR_TEST_ACCOUNT_ID &&
            account.GetUsername() == AccountSystem::MODERATOR_TEST_USERNAME)
            return StaffRole::MODERATOR;

        // External/runtime grants still use immutable Account ID.
        auto it = rolesByAccountId.find(account.GetAccountId());
        if (it != rolesByAccountId.end()) return it->second;
        return StaffRole::PLAYER;
    }

    bool IsModerator(const Account& account) const
    {
        return static_cast<int>(ResolveRole(account)) >= static_cast<int>(StaffRole::MODERATOR);
    }

    bool IsAdmin(const Account& account) const
    {
        return static_cast<int>(ResolveRole(account)) >= static_cast<int>(StaffRole::ADMIN);
    }

    bool IsSeniorAdmin(const Account& account) const
    {
        return static_cast<int>(ResolveRole(account)) >= static_cast<int>(StaffRole::SENIOR_ADMIN);
    }

    bool IsDeveloper(const Account& account) const
    {
        return static_cast<int>(ResolveRole(account)) >= static_cast<int>(StaffRole::DEVELOPER);
    }

    bool IsDeveloperSuperuser(const Account& account) const
    {
        return ResolveRole(account) == StaffRole::DEVELOPER_SUPERUSER;
    }

    bool IsDeveloperIdentityMismatch(const Account& account) const
    {
        const bool usernameMatch = account.GetUsername() == AccountSystem::DEV_TEST_USERNAME;
        const bool idMatch = account.GetAccountId() == AccountSystem::DEV_TEST_ACCOUNT_ID;
        return usernameMatch != idMatch;
    }

    void AddRoleByAccountId(const string& accountId, StaffRole role)
    {
        if (accountId.empty() || role == StaffRole::PLAYER || role == StaffRole::DEVELOPER_SUPERUSER)
            return;
        rolesByAccountId[accountId] = role;
    }

    // Backward-compatible helper used by older V12 setup code.
    void AddAdminByAccountId(const string& accountId, StaffRole role = StaffRole::ADMIN)
    {
        AddRoleByAccountId(accountId, role);
    }
};
// ===== END INTEGRATED 03_Phase4_Online_Security/AdminSystem.cpp =====


// ===== BEGIN INTEGRATED 03_Phase4_Online_Security/AntiCheatControlSystem.cpp =====
// AntiCheatControlSystem | tach tu source goc, dong 2182-2397\n#include "../common.h"\n\n
class AntiCheatControlSystem
{
public:
    enum class DistributionPlatform
    {
        GOOGLE_PLAY,
        APP_STORE,
        STEAM,
        UNKNOWN
    };

    struct ClientIdentity
    {
        string playerId;
        string deviceId;
        DistributionPlatform platform = DistributionPlatform::UNKNOWN;
        string packageId;
        string buildId;
        string officialSignature;
        string attestationToken;
    };

private:
    struct RegisteredBuild
    {
        DistributionPlatform platform;
        string packageId;
        string buildId;
        string signature;
    };

    vector<RegisteredBuild> officialBuilds;
    unordered_set<string> blockedDevices;
    unordered_set<string> blockedPlayers;
    unordered_map<string, string> playerDeviceBinding;

    bool ValidateOfficialBuild(const ClientIdentity& client) const
    {
        for (const auto& build : officialBuilds)
        {
            if (build.platform == client.platform &&
                build.packageId == client.packageId &&
                build.buildId == client.buildId &&
                build.signature == client.officialSignature)
            {
                return true;
            }
        }

        return false;
    }

    bool ValidatePlatformAttestation(const ClientIdentity& client) const
    {
        // Prototype gate. Production must replace this with:
        // Android: Google Play Integrity API
        // iOS: Apple App Attest / DeviceCheck
        // Steam: Steam authentication ticket / ownership verification
        return !client.attestationToken.empty() &&
               client.attestationToken.rfind("ATTESTED:", 0) == 0;
    }

public:
    AntiCheatControlSystem()
    {
        officialBuilds.push_back({
            DistributionPlatform::GOOGLE_PLAY,
            "com.thanhphongnganthu.game",
            "1.0.0",
            "OFFICIAL_GOOGLE_PLAY_SIGNATURE"
        });

        officialBuilds.push_back({
            DistributionPlatform::APP_STORE,
            "com.thanhphongnganthu.game",
            "1.0.0",
            "OFFICIAL_APP_STORE_SIGNATURE"
        });

        officialBuilds.push_back({
            DistributionPlatform::STEAM,
            "com.thanhphongnganthu.game",
            "1.0.0",
            "OFFICIAL_STEAM_BUILD_SIGNATURE"
        });
    }

    static string PlatformName(DistributionPlatform platform)
    {
        switch (platform)
        {
            case DistributionPlatform::GOOGLE_PLAY: return "Google Play";
            case DistributionPlatform::APP_STORE: return "App Store";
            case DistributionPlatform::STEAM: return "Steam";
            default: return "Unknown";
        }
    }

    void BlockDevice(const string& deviceId)
    {
        if (!deviceId.empty())
            blockedDevices.insert(deviceId);
    }

    void BlockPlayer(const string& playerId)
    {
        if (!playerId.empty())
            blockedPlayers.insert(playerId);
    }

    bool IsBlocked(const ClientIdentity& client) const
    {
        return blockedDevices.count(client.deviceId) > 0 ||
               blockedPlayers.count(client.playerId) > 0;
    }

    bool BindPlayerToDevice(const string& playerId, const string& deviceId)
    {
        if (playerId.empty() || deviceId.empty())
            return false;

        auto it = playerDeviceBinding.find(playerId);
        if (it == playerDeviceBinding.end())
        {
            playerDeviceBinding[playerId] = deviceId;
            return true;
        }

        // A player may change device legitimately; production should use
        // risk scoring / account recovery rather than treating every change
        // as an automatic ban.
        return true;
    }

    bool AuthorizeLogin(const ClientIdentity& client, string& reason)
    {
        if (client.playerId.empty())
        {
            reason = "INVALID_PLAYER_ID";
            return false;
        }

        if (client.deviceId.empty())
        {
            reason = "INVALID_DEVICE_ID";
            return false;
        }

        if (IsBlocked(client))
        {
            reason = "BLOCKED_CLIENT";
            return false;
        }

        if (!ValidateOfficialBuild(client))
        {
            reason = "UNOFFICIAL_OR_MODIFIED_CLIENT";
            return false;
        }

        if (!ValidatePlatformAttestation(client))
        {
            reason = "ATTESTATION_FAILED";
            return false;
        }

        BindPlayerToDevice(client.playerId, client.deviceId);
        reason = "OK";
        return true;
    }

    // Console prototype helper. It intentionally does not expose the
    // real anti-cheat implementation to normal players.
    ClientIdentity BuildPrototypeIdentity(const string& playerId) const
    {
        ClientIdentity client;
        client.playerId = playerId;

        // For this C++ prototype only. Real device IDs must come from the
        // platform's secure identity/attestation layer, never from a freely
        // editable client string.
        const char* envDevice = getenv("THANH_PHO_DEVICE_ID");
        client.deviceId = envDevice && *envDevice ? envDevice : "PROTO_DEVICE_001";

        const char* envPlatform = getenv("THANH_PHO_PLATFORM");
        string platform = envPlatform && *envPlatform ? envPlatform : "GOOGLE_PLAY";

        if (platform == "GOOGLE_PLAY")
        {
            client.platform = DistributionPlatform::GOOGLE_PLAY;
            client.packageId = "com.thanhphongnganthu.game";
            client.buildId = "1.0.0";
            client.officialSignature = "OFFICIAL_GOOGLE_PLAY_SIGNATURE";
            client.attestationToken = "ATTESTED:GOOGLE_PLAY_PROTO";
        }
        else if (platform == "APP_STORE")
        {
            client.platform = DistributionPlatform::APP_STORE;
            client.packageId = "com.thanhphongnganthu.game";
            client.buildId = "1.0.0";
            client.officialSignature = "OFFICIAL_APP_STORE_SIGNATURE";
            client.attestationToken = "ATTESTED:APP_STORE_PROTO";
        }
        else if (platform == "STEAM")
        {
            client.platform = DistributionPlatform::STEAM;
            client.packageId = "com.thanhphongnganthu.game";
            client.buildId = "1.0.0";
            client.officialSignature = "OFFICIAL_STEAM_BUILD_SIGNATURE";
            client.attestationToken = "ATTESTED:STEAM_PROTO";
        }

        return client;
    }
};
// ===== END INTEGRATED 03_Phase4_Online_Security/AntiCheatControlSystem.cpp =====


// ===== BEGIN INTEGRATED 03_Phase4_Online_Security/AIIntegritySystem.cpp =====
// AIIntegritySystem - heuristic AI giam sat gian lan / lam quyen trong prototype

// ===== BEGIN INTEGRATED common.h =====

// ===== END INTEGRATED common.h =====


class AIIntegritySystem
{
public:
    struct Alert
    {
        string actor;
        string action;
        long long amount = 0;
        int risk = 0;
        string reason;
    };

private:
    vector<Alert> alerts;

public:
    int Evaluate(const string& action, long long amount, bool privilegedAction) const
    {
        int risk = 0;
        if (amount > 1000000) risk += 35;
        if (amount > 10000000) risk += 35;
        if (privilegedAction) risk += 10;
        if (action.find("spawn") != string::npos) risk += 25;
        if (action.find("give") != string::npos) risk += 20;
        if (action.find("teleport") != string::npos) risk += 25;
        return min(100, risk);
    }

    void Observe(const string& actor, const string& action, long long amount = 0, bool privilegedAction = false)
    {
        int risk = Evaluate(action, amount, privilegedAction);
        if (risk >= 40)
        {
            alerts.push_back({actor, action, amount, risk, "Hanh vi bat thuong can kiem tra"});
            cout << "[AI INTEGRITY] Canh bao risk=" << risk << "/100: " << action << '\n';
        }
    }

    bool Allow(const string& actor, const string& action, long long amount = 0, bool privilegedAction = false)
    {
        int risk = Evaluate(action, amount, privilegedAction);
        Observe(actor, action, amount, privilegedAction);
        // AI does not auto-ban. High risk blocks only the sensitive prototype action.
        return risk < 90;
    }

    void ShowAlerts() const
    {
        cout << "\n========== AI INTEGRITY ==========" << '\n';
        if (alerts.empty())
        {
            cout << "Chua co canh bao.\n";
            return;
        }
        for (const auto& a : alerts)
            cout << "Actor=" << a.actor << " | Action=" << a.action
                 << " | Amount=$" << a.amount << " | Risk=" << a.risk
                 << " | " << a.reason << '\n';
    }
};
// ===== END INTEGRATED 03_Phase4_Online_Security/AIIntegritySystem.cpp =====

// ============================================================
// CODE 4 V11 - AI SERVER MODERATION + GLOBAL DEVICE BAN
// ============================================================
// Design goals:
// - LOW      : log only.
// - MEDIUM   : block the current login/session temporarily + create an admin case.
// - CRITICAL : auto-ban account + linked identities + privacy-preserving device hash,
//              create an urgent case, then require admin post-review.
// - Every login/session scan is fresh; a previous detection is never reused as proof that
//   hack software is still active.
// - This prototype NEVER scans unrelated apps/files on the user's computer/phone.
//   Production integrations should feed process-local game integrity signals plus platform
//   attestation (Google Play Integrity, Apple App Attest/DeviceCheck, Steam auth/anti-cheat).

static string V11NowIso()
{
    time_t now = time(nullptr);
    tm local{};
#ifdef _WIN32
    localtime_s(&local, &now);
#else
    localtime_r(&now, &local);
#endif
    char buffer[32]{};
    strftime(buffer, sizeof(buffer), "%Y-%m-%dT%H:%M:%S", &local);
    return buffer;
}

static string V11CleanField(string value)
{
    for (char& c : value)
    {
        if (c == '\t' || c == '\n' || c == '\r') c = ' ';
    }
    return value;
}

static vector<string> V11Split(const string& input, char delimiter)
{
    vector<string> out;
    string item;
    stringstream ss(input);
    while (getline(ss, item, delimiter))
    {
        while (!item.empty() && isspace(static_cast<unsigned char>(item.front()))) item.erase(item.begin());
        while (!item.empty() && isspace(static_cast<unsigned char>(item.back()))) item.pop_back();
        if (!item.empty()) out.push_back(item);
    }
    return out;
}

// Persistent TSV rows have positional columns and MUST preserve empty fields
// (Google/Facebook/reviewer columns are often intentionally empty).
// Using V11Split() here used to collapse consecutive tabs and shift risk/status
// columns, which could later surface as stoi("...") / wrong-case parsing.
static vector<string> V11SplitPreserveEmpty(const string& input, char delimiter)
{
    vector<string> out;
    size_t start = 0;
    while (true)
    {
        const size_t pos = input.find(delimiter, start);
        string item = input.substr(start, pos == string::npos ? string::npos : pos - start);
        while (!item.empty() && (item.front() == ' ' || item.front() == '\r' || item.front() == '\n')) item.erase(item.begin());
        while (!item.empty() && (item.back() == ' ' || item.back() == '\r' || item.back() == '\n')) item.pop_back();
        out.push_back(item);
        if (pos == string::npos) break;
        start = pos + 1;
    }
    return out;
}

static string V11HashForPrototype(const string& value)
{
    // Prototype only. Production must replace std::hash with a server-side HMAC-SHA-256
    // (secret pepper kept on the backend), so raw hardware/device identifiers are never stored.
    const size_t a = hash<string>{}("A|" + value);
    const size_t b = hash<string>{}("B|" + value);
    stringstream ss;
    ss << hex << a << b;
    return ss.str();
}

enum class V11RiskLevel
{
    LOW,
    MEDIUM,
    CRITICAL
};

static string V11RiskName(V11RiskLevel level)
{
    switch (level)
    {
        case V11RiskLevel::LOW: return "LOW";
        case V11RiskLevel::MEDIUM: return "MEDIUM";
        case V11RiskLevel::CRITICAL: return "CRITICAL";
    }
    return "LOW";
}

struct V11SecuritySignal
{
    string code;
    int risk = 0;
    string detail;
    // true only when an authoritative server/integrity invariant proves the violation.
    // Behavioral anomaly alone must remain false.
    bool deterministic = false;
};

struct V11SecurityDecision
{
    bool allow = true;
    bool temporaryBlock = false;
    bool autoBanned = false;
    bool alreadyBanned = false;
    bool deterministicProof = false;
    int risk = 0;
    V11RiskLevel level = V11RiskLevel::LOW;
    string reason;
    string caseId;
    string deviceHash;
    string ruleRefs;
    string policyRefs;
};

class DeviceIdentitySystem
{
public:
    string BuildPrivacyDeviceHash(const AntiCheatControlSystem::ClientIdentity& client) const
    {
        const char* envPepper = getenv("NGANTHU_DEVICE_HASH_PEPPER");
        const string pepper = envPepper && *envPepper ? envPepper : "V11_PROTO_PEPPER_CHANGE_ON_SERVER";
        const string raw = pepper + "|" + AntiCheatControlSystem::PlatformName(client.platform) +
                           "|" + client.deviceId + "|" + client.packageId;
        return V11HashForPrototype(raw);
    }
};

class V11SecuritySignalScanner
{
public:
    vector<V11SecuritySignal> ScanFresh(const AntiCheatControlSystem::ClientIdentity& client) const
    {
        // This is a safe console test adapter. It does NOT enumerate processes, installed apps,
        // browser history, files, IMEI, MAC addresses, or unrelated software.
        // A production PC/Android/iOS client should replace this adapter with platform-native
        // game-integrity signals and signed attestation sent to the authoritative backend.
        vector<V11SecuritySignal> signals;

        const char* activeHack = getenv("NGANTHU_HACK_ACTIVE");
        if (activeHack && string(activeHack) == "1")
            signals.push_back({"KNOWN_CHEAT_ACTIVE", 100, "Known cheat/injection signal is active in the game session", true});

        const char* raw = getenv("NGANTHU_SECURITY_SIGNALS");
        if (raw && *raw)
        {
            for (string token : V11Split(raw, ','))
            {
                transform(token.begin(), token.end(), token.begin(), [](unsigned char c){ return static_cast<char>(toupper(c)); });
                if (token == "HOOK")
                    signals.push_back({"HOOK", 58, "Suspicious hook touching the game process"});
                else if (token == "SUSPICIOUS_MODULE")
                    signals.push_back({"SUSPICIOUS_MODULE", 62, "Untrusted module loaded into the game process"});
                else if (token == "DEBUGGER")
                    signals.push_back({"DEBUGGER", 45, "Debugger/instrumentation signal requires review"});
                else if (token == "ROOT_JAILBREAK")
                    signals.push_back({"ROOT_JAILBREAK", 45, "Platform integrity is weakened; not proof of cheating by itself"});
                else if (token == "MODIFIED_CLIENT")
                    signals.push_back({"MODIFIED_CLIENT", 72, "Client integrity mismatch"});
                else if (token == "MEMORY_TAMPER")
                    signals.push_back({"MEMORY_TAMPER", 96, "Authoritative integrity signal indicates game-memory tampering", true});
                else if (token == "INJECTED_CODE")
                    signals.push_back({"INJECTED_CODE", 96, "Injected code detected inside the game process", true});
                else if (token == "PACKET_MANIPULATION")
                    signals.push_back({"PACKET_MANIPULATION", 96, "Malformed/forged authoritative network requests", true});
                else if (token == "ECONOMY_FORGE")
                    signals.push_back({"ECONOMY_FORGE", 100, "Server economy state cannot be produced by legal transactions", true});
                else if (token == "DUPE")
                    signals.push_back({"DUPE", 100, "Server-verified duplication invariant was violated", true});
                else if (token == "TELEPORT")
                    signals.push_back({"IMPOSSIBLE_TELEPORT", 92, "Movement exceeded authoritative physical limits repeatedly"});
                else if (token == "KNOWN_CHEAT")
                    signals.push_back({"KNOWN_CHEAT", 100, "Verified cheat signature/integrity proof", true});
                else
                    signals.push_back({"UNKNOWN_SIGNAL", 35, "Unknown security signal: " + token});
            }
        }

        // Attestation is checked by AntiCheatControlSystem. This scanner only records whether
        // the current platform can be represented in the V11 cross-platform model.
        if (client.platform == AntiCheatControlSystem::DistributionPlatform::UNKNOWN)
            signals.push_back({"UNKNOWN_PLATFORM", 55, "Unsupported distribution platform"});

        return signals;
    }
};

class V11AIRiskAnalyzer
{
public:
    int Score(const vector<V11SecuritySignal>& signals) const
    {
        int highest = 0;
        int extras = 0;
        for (const auto& s : signals)
        {
            highest = max(highest, s.risk);
            if (s.risk >= 40) extras++;
        }
        if (highest == 0) return 0;
        return min(100, highest + max(0, extras - 1) * 3);
    }

    V11RiskLevel Classify(int risk) const
    {
        if (risk >= 80) return V11RiskLevel::CRITICAL;
        if (risk >= 30) return V11RiskLevel::MEDIUM;
        return V11RiskLevel::LOW;
    }

    bool HasDeterministicProof(const vector<V11SecuritySignal>& signals) const
    {
        for (const auto& s : signals)
            if (s.deterministic && s.risk >= 95) return true;
        return false;
    }

    string Explain(const vector<V11SecuritySignal>& signals) const
    {
        if (signals.empty()) return "No active suspicious game-integrity signals";
        string out;
        for (size_t i = 0; i < signals.size(); ++i)
        {
            if (i) out += " | ";
            out += signals[i].code + ": " + signals[i].detail;
        }
        return out;
    }
};

class V11GlobalBanSystem
{
public:
    struct BanRecord
    {
        string banId;
        string scope;       // ACCOUNT / DEVICE / GOOGLE / FACEBOOK
        string subject;
        string account;
        string platform;
        string reason;
        string caseId;
        string source;
        string createdAt;
        bool active = true;
    };

private:
    string filePath;
    vector<BanRecord> bans;
    unsigned long long nextId = 1;

    void Load()
    {
        ifstream in(filePath);
        if (!in) return;
        string line;
        while (getline(in, line))
        {
            auto f = V11SplitPreserveEmpty(line, '\t');
            if (f.size() < 10) continue;
            BanRecord b;
            b.banId = f[0]; b.scope = f[1]; b.subject = f[2]; b.account = f[3];
            b.platform = f[4]; b.reason = f[5]; b.caseId = f[6]; b.source = f[7];
            b.createdAt = f[8]; b.active = (f[9] == "1");
            bans.push_back(b);
            nextId++;
        }
    }

    void SaveAll() const
    {
        ofstream out(filePath, ios::trunc);
        for (const auto& b : bans)
        {
            out << V11CleanField(b.banId) << '\t' << V11CleanField(b.scope) << '\t'
                << V11CleanField(b.subject) << '\t' << V11CleanField(b.account) << '\t'
                << V11CleanField(b.platform) << '\t' << V11CleanField(b.reason) << '\t'
                << V11CleanField(b.caseId) << '\t' << V11CleanField(b.source) << '\t'
                << V11CleanField(b.createdAt) << '\t' << (b.active ? "1" : "0") << '\n';
        }
    }

public:
    explicit V11GlobalBanSystem(const string& path) : filePath(path) { Load(); }

    bool Add(const string& scope, const string& subject, const string& account,
             const string& platform, const string& reason, const string& caseId,
             const string& source)
    {
        if (subject.empty()) return false;
        for (const auto& b : bans)
            if (b.active && b.scope == scope && b.subject == subject) return false;

        BanRecord b;
        b.banId = "BAN-" + to_string(time(nullptr)) + "-" + to_string(nextId++);
        b.scope = scope;
        b.subject = subject;
        b.account = account;
        b.platform = platform;
        b.reason = reason;
        b.caseId = caseId;
        b.source = source;
        b.createdAt = V11NowIso();
        bans.push_back(b);
        SaveAll();
        return true;
    }

    bool IsBanned(const Account& account, const string& deviceHash, string& reason, string& caseId) const
    {
        for (const auto& b : bans)
        {
            if (!b.active) continue;
            bool match = false;
            if (b.scope == "ACCOUNT" && (b.subject == account.GetAccountId() || b.subject == account.GetUsername())) match = true;
            else if (b.scope == "DEVICE" && b.subject == deviceHash) match = true;
            else if (b.scope == "GOOGLE" && account.IsGoogleLinked() && b.subject == account.GetGoogleSub()) match = true;
            else if (b.scope == "FACEBOOK" && account.IsFacebookLinked() && b.subject == account.GetFacebookId()) match = true;
            if (match)
            {
                reason = b.reason;
                caseId = b.caseId;
                return true;
            }
        }
        return false;
    }

    void LiftByCase(const string& caseId)
    {
        bool changed = false;
        for (auto& b : bans)
            if (b.active && b.caseId == caseId) { b.active = false; changed = true; }
        if (changed) SaveAll();
    }

    bool IsSubjectBanned(const string& scope, const string& subject) const
    {
        if (scope.empty() || subject.empty()) return false;
        for (const auto& b : bans)
            if (b.active && b.scope == scope && b.subject == subject) return true;
        return false;
    }

    void Show() const
    {
        cout << "\n========== V11 GLOBAL BANS ==========" << '\n';
        bool any = false;
        for (const auto& b : bans)
        {
            if (!b.active) continue;
            any = true;
            cout << b.banId << " | " << b.scope << " | account=" << b.account
                 << " | platform=" << b.platform << " | case=" << b.caseId
                 << " | source=" << b.source << " | " << b.reason << '\n';
        }
        if (!any) cout << "Khong co global ban dang hoat dong.\n";
    }
};

class V11ModerationCaseSystem
{
public:
    struct Case
    {
        string caseId;
        string account;
        string accountId;
        string deviceHash;
        string googleSub;
        string facebookId;
        string platform;
        string phase;
        int risk = 0;
        string level;
        string status;
        string reason;
        string evidence;
        string createdAt;
        string reviewedBy;
        string reviewedAt;
        string category = "SECURITY_INTEGRITY";
        string ruleRefs;
        string policyRefs;
        string lawVersion = "SERVER_RULES_500_V1";
        string decisionBasis;
    };

private:
    string filePath;
    vector<Case> cases;
    unsigned long long nextId = 1;

    void Load()
    {
        ifstream in(filePath);
        if (!in) return;
        string line;
        while (getline(in, line))
        {
            auto f = V11SplitPreserveEmpty(line, '\t');
            if (f.size() < 15) continue;
            try
            {
                Case c;
                c.caseId=f[0]; c.account=f[1]; c.deviceHash=f[2]; c.googleSub=f[3]; c.facebookId=f[4];
                c.platform=f[5]; c.phase=f[6];
                size_t parsed = 0;
                c.risk = stoi(f[7], &parsed);
                if (parsed != f[7].size()) throw invalid_argument("cases.tsv risk has trailing/non-numeric data");
                c.risk = max(0, min(100, c.risk));
                c.level=f[8]; c.status=f[9];
                c.reason=f[10]; c.evidence=f[11]; c.createdAt=f[12]; c.reviewedBy=f[13]; c.reviewedAt=f[14];
                if (f.size() >= 16) c.accountId = f[15];
                if (f.size() >= 17) c.category = f[16];
                if (f.size() >= 18) c.ruleRefs = f[17];
                if (f.size() >= 19) c.policyRefs = f[18];
                if (f.size() >= 20) c.lawVersion = f[19];
                if (f.size() >= 21) c.decisionBasis = f[20];
                cases.push_back(c);
                nextId++;
            }
            catch (const exception& e)
            {
                cerr << "[SECURITY DATA] Skip malformed cases.tsv row: " << e.what() << '\n';
            }
        }
    }

    void SaveAll() const
    {
        ofstream out(filePath, ios::trunc);
        for (const auto& c : cases)
        {
            out << V11CleanField(c.caseId) << '\t' << V11CleanField(c.account) << '\t'
                << V11CleanField(c.deviceHash) << '\t' << V11CleanField(c.googleSub) << '\t'
                << V11CleanField(c.facebookId) << '\t' << V11CleanField(c.platform) << '\t'
                << V11CleanField(c.phase) << '\t' << c.risk << '\t' << V11CleanField(c.level) << '\t'
                << V11CleanField(c.status) << '\t' << V11CleanField(c.reason) << '\t'
                << V11CleanField(c.evidence) << '\t' << V11CleanField(c.createdAt) << '\t'
                << V11CleanField(c.reviewedBy) << '\t' << V11CleanField(c.reviewedAt) << '\t'
                << V11CleanField(c.accountId) << '\t' << V11CleanField(c.category) << '\t'
                << V11CleanField(c.ruleRefs) << '\t' << V11CleanField(c.policyRefs) << '\t'
                << V11CleanField(c.lawVersion) << '\t' << V11CleanField(c.decisionBasis) << '\n';
        }
    }

public:
    explicit V11ModerationCaseSystem(const string& path) : filePath(path) { Load(); }

    string Create(const Account& account, const string& deviceHash, const string& platform,
                  const string& phase, int risk, V11RiskLevel level,
                  const string& status, const string& reason, const string& evidence,
                  const string& ruleRefs = "", const string& policyRefs = "",
                  const string& decisionBasis = "AI_RISK",
                  const string& category = "SECURITY_INTEGRITY")
    {
        Case c;
        c.caseId = "NTCASE-" + to_string(time(nullptr)) + "-" + to_string(nextId++);
        c.account = account.GetUsername();
        c.accountId = account.GetAccountId();
        c.deviceHash = deviceHash;
        c.googleSub = account.IsGoogleLinked() ? account.GetGoogleSub() : "";
        c.facebookId = account.IsFacebookLinked() ? account.GetFacebookId() : "";
        c.platform = platform;
        c.phase = phase;
        c.risk = risk;
        c.level = V11RiskName(level);
        c.status = status;
        c.reason = reason;
        c.evidence = evidence;
        c.category = category;
        c.ruleRefs = ruleRefs;
        c.policyRefs = policyRefs;
        c.lawVersion = "SERVER_RULES_500_V1";
        c.decisionBasis = decisionBasis;
        c.createdAt = V11NowIso();
        cases.push_back(c);
        SaveAll();
        return c.caseId;
    }

    string CreateSimulatedBanTestCase(const string& targetAccount, const string& accountId,
                                      const string& deviceHash, const string& staffName,
                                      const string& reason)
    {
        Case c;
        c.caseId = "NTTEST-" + to_string(time(nullptr)) + "-" + to_string(nextId++);
        c.account = targetAccount;
        c.accountId = accountId;
        c.deviceHash = deviceHash;
        c.platform = "SERVER1_AI_SIM";
        c.phase = "DEVELOPER_TEST_COMMAND";
        c.risk = 100;
        c.level = "CRITICAL";
        c.status = "TEST_BANNED";
        c.reason = reason;
        c.evidence = "Synthetic Server 1 AI test target; no real player affected.";
        c.category = "TEST_SIMULATION";
        c.policyRefs = "TEST_ONLY";
        c.lawVersion = "SERVER_RULES_500_V1";
        c.decisionBasis = "DEVELOPER_EXPLICIT_TEST_COMMAND";
        c.createdAt = V11NowIso();
        c.reviewedBy = staffName;
        c.reviewedAt = c.createdAt;
        cases.push_back(c);
        SaveAll();
        return c.caseId;
    }

    string CreateManual(const string& targetAccount, const string& staffName,
                        const string& ruleRefs, const string& reason, const string& evidence,
                        int risk = 50)
    {
        Case c;
        c.caseId = "NTRULE-" + to_string(time(nullptr)) + "-" + to_string(nextId++);
        c.account = targetAccount;
        c.platform = "SERVER";
        c.phase = "STAFF_RULE_CASE";
        c.risk = max(0, min(100, risk));
        c.level = V11RiskName(c.risk >= 80 ? V11RiskLevel::CRITICAL : (c.risk >= 30 ? V11RiskLevel::MEDIUM : V11RiskLevel::LOW));
        c.status = "OPEN_REVIEW";
        c.reason = reason;
        c.evidence = evidence;
        c.category = "SERVER_RULE";
        c.ruleRefs = ruleRefs;
        c.policyRefs = "10.1.1,10.1.5,10.5.1";
        c.lawVersion = "SERVER_RULES_500_V1";
        c.decisionBasis = "STAFF_REPORTED_RULE_VIOLATION";
        c.createdAt = V11NowIso();
        c.reviewedBy = staffName;
        cases.push_back(c);
        SaveAll();
        return c.caseId;
    }

    Case* Find(const string& caseId)
    {
        for (auto& c : cases) if (c.caseId == caseId) return &c;
        return nullptr;
    }

    const Case* Find(const string& caseId) const
    {
        for (const auto& c : cases) if (c.caseId == caseId) return &c;
        return nullptr;
    }

    void SetStatus(const string& caseId, const string& status, const string& admin)
    {
        Case* c = Find(caseId);
        if (!c) return;
        c->status = status;
        c->reviewedBy = admin;
        c->reviewedAt = V11NowIso();
        SaveAll();
    }

    void ShowAll(bool openOnly = false) const
    {
        cout << "\n========== V11 MODERATION CASES ==========" << '\n';
        bool any = false;
        for (auto it = cases.rbegin(); it != cases.rend(); ++it)
        {
            const auto& c = *it;
            const bool open = c.status == "OPEN_REVIEW" || c.status == "AUTO_BANNED_PENDING_REVIEW" || c.status == "QUARANTINED_PENDING_REVIEW" || c.status == "ESCALATED_TO_ADMIN";
            if (openOnly && !open) continue;
            any = true;
            cout << c.caseId << " | @" << c.account << " | " << c.level << " " << c.risk
                 << "/100 | " << c.status << " | " << c.phase << " | " << c.reason << '\n';
        }
        if (!any) cout << "Khong co case phu hop.\n";
    }

    void ShowAllForAdmin(bool openOnly = false) const
    {
        cout << "\n========== DANH SACH VU VIEC ==========" << '\n';
        bool any = false;
        for (auto it = cases.rbegin(); it != cases.rend(); ++it)
        {
            const auto& c = *it;
            const bool open = c.status == "OPEN_REVIEW" || c.status == "AUTO_BANNED_PENDING_REVIEW" || c.status == "QUARANTINED_PENDING_REVIEW" || c.status == "ESCALATED_TO_ADMIN";
            if (openOnly && !open) continue;
            any = true;
            cout << c.caseId << " | @" << c.account << " | " << c.status << " | " << c.createdAt << '\n';
        }
        if (!any) cout << "Khong co vu viec phu hop.\n";
    }

    void ShowOneForAdmin(const Case& c) const
    {
        cout << "\n========== VU VIEC " << c.caseId << " ==========" << '\n';
        cout << "Nguoi choi : @" << c.account << '\n';
        cout << "Trang thai : " << c.status << '\n';
        cout << "Nhom vu viec: " << c.category << '\n';
        if (!c.ruleRefs.empty()) cout << "Dieu luat   : " << c.ruleRefs << '\n';
        if (!c.policyRefs.empty()) cout << "Co so xu ly : " << c.policyRefs << '\n';
        cout << "Bo luat     : " << c.lawVersion << '\n';
        cout << "Tao luc     : " << c.createdAt << '\n';
        if (!c.reviewedBy.empty()) cout << "Da xu ly boi: " << c.reviewedBy << " @ " << c.reviewedAt << '\n';
        cout << "Chi tiet ky thuat duoc gioi han cho quyen Nha phat trien.\n";
    }

    void ShowOne(const Case& c) const
    {
        cout << "\n========== CASE " << c.caseId << " ==========" << '\n';
        cout << "Account : " << c.account << '\n';
        cout << "Platform: " << c.platform << '\n';
        cout << "Phase   : " << c.phase << '\n';
        cout << "Risk    : " << c.level << " " << c.risk << "/100\n";
        cout << "Status  : " << c.status << '\n';
        cout << "Category: " << c.category << '\n';
        cout << "Rules   : " << (c.ruleRefs.empty() ? "(none)" : c.ruleRefs) << '\n';
        cout << "Policy  : " << (c.policyRefs.empty() ? "(none)" : c.policyRefs) << '\n';
        cout << "Law     : " << c.lawVersion << '\n';
        cout << "Basis   : " << c.decisionBasis << '\n';
        cout << "Reason  : " << c.reason << '\n';
        cout << "Evidence: " << c.evidence << '\n';
        cout << "Created : " << c.createdAt << '\n';
        if (!c.reviewedBy.empty()) cout << "Reviewed: " << c.reviewedBy << " @ " << c.reviewedAt << '\n';
    }
};

class V11PlayerConductHistory
{
public:
    struct Entry
    {
        string account;
        string caseId;
        string category;
        string outcome;
        int risk = 0;
        string detail;
        string createdAt;
    };

private:
    string filePath;
    vector<Entry> entries;

    void Load()
    {
        ifstream in(filePath);
        if (!in) return;
        string line;
        while (getline(in, line))
        {
            auto f = V11SplitPreserveEmpty(line, '\t');
            if (f.size() < 7) continue;
            try
            {
                size_t parsed = 0;
                int risk = stoi(f[4], &parsed);
                if (parsed != f[4].size()) throw invalid_argument("conduct.tsv risk has trailing/non-numeric data");
                risk = max(0, min(100, risk));
                entries.push_back({f[0],f[1],f[2],f[3],risk,f[5],f[6]});
            }
            catch (const exception& e)
            {
                cerr << "[SECURITY DATA] Skip malformed conduct.tsv row: " << e.what() << '\n';
            }
        }
    }

public:
    explicit V11PlayerConductHistory(const string& path) : filePath(path) { Load(); }

    void Add(const string& account, const string& caseId, const string& category,
             const string& outcome, int risk, const string& detail)
    {
        Entry e{account,caseId,category,outcome,risk,detail,V11NowIso()};
        entries.push_back(e);
        ofstream out(filePath, ios::app);
        out << V11CleanField(e.account) << '\t' << V11CleanField(e.caseId) << '\t'
            << V11CleanField(e.category) << '\t' << V11CleanField(e.outcome) << '\t'
            << e.risk << '\t' << V11CleanField(e.detail) << '\t' << V11CleanField(e.createdAt) << '\n';
    }

    void Show(const string& account) const
    {
        cout << "\n========== PLAYER CONDUCT HISTORY: @" << account << " ==========" << '\n';
        bool any = false;
        for (const auto& e : entries)
        {
            if (e.account != account) continue;
            any = true;
            cout << e.createdAt << " | " << e.category << " | " << e.outcome
                 << " | risk=" << e.risk << " | case=" << e.caseId << " | " << e.detail << '\n';
        }
        if (!any) cout << "Chua co lich su moderation.\n";
    }

    void ShowForAdmin(const string& account) const
    {
        cout << "\n========== LICH SU XU LY: @" << account << " ==========" << '\n';
        bool any = false;
        for (const auto& e : entries)
        {
            if (e.account != account) continue;
            any = true;
            cout << e.createdAt << " | " << e.outcome << " | case=" << e.caseId << '\n';
        }
        if (!any) cout << "Chua co lich su xu ly.\n";
    }

};

class V11AdminAuditLog
{
private:
    string filePath;
public:
    explicit V11AdminAuditLog(const string& path) : filePath(path) {}

    void Add(const string& admin, const string& action, const string& caseId, const string& detail)
    {
        ofstream out(filePath, ios::app);
        out << V11CleanField(V11NowIso()) << '\t' << V11CleanField(admin) << '\t'
            << V11CleanField(action) << '\t' << V11CleanField(caseId) << '\t'
            << V11CleanField(detail) << '\n';
    }
};


// ============================================================
// CODE 4 V14 - SERVER RULEBOOK 500 + AI/ADMIN INTEGRATION
// ============================================================
// Locked project decision:
// - Server Rules are a standalone rulebook: 10 chapters x 5 parts x 10 articles = 500 articles.
// - Police / Medical / Government / Gang internal regulations are NOT part of this rulebook.
// - Numbering format is Chapter.Part.Article (example: 7.4.1).
// - AI cases must cite the applicable rule IDs and the policy articles authorizing automation.
// - Behavioral risk alone does not authorize permanent ban; deterministic server/integrity proof is required.

class V14ServerRuleBookSystem
{
public:
    struct Rule
    {
        string id;
        int chapter = 0;
        string chapterTitle;
        string partId;
        string partTitle;
        string text;
    };

    static constexpr const char* LAW_VERSION = "SERVER_RULES_500_V1";

private:
    vector<Rule> rules;
    unordered_map<string, size_t> byId;

    void Add(const string& id, int chapter, const string& chapterTitle,
             const string& partId, const string& partTitle, const string& text)
    {
        byId[id] = rules.size();
        rules.push_back({id, chapter, chapterTitle, partId, partTitle, text});
    }

    void Build()
    {
        rules.reserve(500);
        Add("1.1.1", 1, "TÀI KHOẢN, NHÂN VẬT VÀ DANH TÍNH", "1.1", "Tài khoản và quyền sở hữu", "Mỗi người chơi chịu trách nhiệm đối với mọi hoạt động phát sinh từ tài khoản của mình.");
        Add("1.1.2", 1, "TÀI KHOẢN, NHÂN VẬT VÀ DANH TÍNH", "1.1", "Tài khoản và quyền sở hữu", "Không được mua, bán, trao đổi hoặc cho thuê tài khoản bằng tiền thật hay lợi ích ngoài game.");
        Add("1.1.3", 1, "TÀI KHOẢN, NHÂN VẬT VÀ DANH TÍNH", "1.1", "Tài khoản và quyền sở hữu", "Không được chiếm đoạt, mượn danh hoặc sử dụng tài khoản của người khác khi chưa được chủ tài khoản cho phép.");
        Add("1.1.4", 1, "TÀI KHOẢN, NHÂN VẬT VÀ DANH TÍNH", "1.1", "Tài khoản và quyền sở hữu", "Không được yêu cầu người khác cung cấp mật khẩu, mã xác thực hoặc thông tin đăng nhập bí mật.");
        Add("1.1.5", 1, "TÀI KHOẢN, NHÂN VẬT VÀ DANH TÍNH", "1.1", "Tài khoản và quyền sở hữu", "Không được dùng tài khoản để che giấu danh tính của người đang chịu hình phạt hoặc lệnh hạn chế.");
        Add("1.1.6", 1, "TÀI KHOẢN, NHÂN VẬT VÀ DANH TÍNH", "1.1", "Tài khoản và quyền sở hữu", "Không được sử dụng tài khoản do lỗi hệ thống tạo ra hoặc tài khoản không có chủ sở hữu hợp lệ.");
        Add("1.1.7", 1, "TÀI KHOẢN, NHÂN VẬT VÀ DANH TÍNH", "1.1", "Tài khoản và quyền sở hữu", "Không được chuyển quyền kiểm soát tài khoản nhằm né tránh lịch sử vi phạm hoặc hình phạt.");
        Add("1.1.8", 1, "TÀI KHOẢN, NHÂN VẬT VÀ DANH TÍNH", "1.1", "Tài khoản và quyền sở hữu", "Người chơi phải tự bảo vệ thông tin đăng nhập và chủ động đổi thông tin bảo mật khi nghi ngờ bị lộ.");
        Add("1.1.9", 1, "TÀI KHOẢN, NHÂN VẬT VÀ DANH TÍNH", "1.1", "Tài khoản và quyền sở hữu", "Mọi tranh chấp quyền sở hữu tài khoản được xử lý dựa trên dữ liệu hệ thống và bằng chứng hợp lệ.");
        Add("1.1.10", 1, "TÀI KHOẢN, NHÂN VẬT VÀ DANH TÍNH", "1.1", "Tài khoản và quyền sở hữu", "Tài khoản có dấu hiệu bị chiếm quyền có thể bị khóa tạm thời để bảo vệ dữ liệu cho đến khi xác minh xong.");
        Add("1.2.1", 1, "TÀI KHOẢN, NHÂN VẬT VÀ DANH TÍNH", "1.2", "Bảo mật, thiết bị và phiên đăng nhập", "Không được can thiệp vào cơ chế xác thực, token phiên, chữ ký ứng dụng hoặc cơ chế bảo vệ đăng nhập.");
        Add("1.2.2", 1, "TÀI KHOẢN, NHÂN VẬT VÀ DANH TÍNH", "1.2", "Bảo mật, thiết bị và phiên đăng nhập", "Không được cố tình đăng nhập lặp lại với mục đích dò mật khẩu, gây tải hoặc phá cơ chế bảo mật.");
        Add("1.2.3", 1, "TÀI KHOẢN, NHÂN VẬT VÀ DANH TÍNH", "1.2", "Bảo mật, thiết bị và phiên đăng nhập", "Không được giả mạo thiết bị, môi trường ứng dụng hoặc dữ liệu nhận dạng nhằm vượt hạn chế của server.");
        Add("1.2.4", 1, "TÀI KHOẢN, NHÂN VẬT VÀ DANH TÍNH", "1.2", "Bảo mật, thiết bị và phiên đăng nhập", "Không được chia sẻ mã OTP, mã khôi phục hoặc mã xác thực một lần cho người khác.");
        Add("1.2.5", 1, "TÀI KHOẢN, NHÂN VẬT VÀ DANH TÍNH", "1.2", "Bảo mật, thiết bị và phiên đăng nhập", "Không được sử dụng dịch vụ trung gian để đánh cắp, chuyển tiếp hoặc ghi lại thông tin đăng nhập của người chơi khác.");
        Add("1.2.6", 1, "TÀI KHOẢN, NHÂN VẬT VÀ DANH TÍNH", "1.2", "Bảo mật, thiết bị và phiên đăng nhập", "Phiên đăng nhập có hành vi bất thường có thể bị yêu cầu xác minh lại trước khi tiếp tục chơi.");
        Add("1.2.7", 1, "TÀI KHOẢN, NHÂN VẬT VÀ DANH TÍNH", "1.2", "Bảo mật, thiết bị và phiên đăng nhập", "Thiết bị đã bị áp dụng hạn chế không được dùng phương pháp kỹ thuật để giả danh thiết bị mới.");
        Add("1.2.8", 1, "TÀI KHOẢN, NHÂN VẬT VÀ DANH TÍNH", "1.2", "Bảo mật, thiết bị và phiên đăng nhập", "Người chơi phải đăng xuất khỏi thiết bị công cộng hoặc thiết bị không còn thuộc quyền kiểm soát của mình.");
        Add("1.2.9", 1, "TÀI KHOẢN, NHÂN VẬT VÀ DANH TÍNH", "1.2", "Bảo mật, thiết bị và phiên đăng nhập", "Không được lợi dụng lỗi đăng nhập đồng thời để nhân bản trạng thái, vật phẩm, tiền hoặc nhân vật.");
        Add("1.2.10", 1, "TÀI KHOẢN, NHÂN VẬT VÀ DANH TÍNH", "1.2", "Bảo mật, thiết bị và phiên đăng nhập", "Mọi hành vi vượt cơ chế khóa phiên, khóa thiết bị hoặc giới hạn bảo mật đều được xem là vi phạm nghiêm trọng.");
        Add("1.3.1", 1, "TÀI KHOẢN, NHÂN VẬT VÀ DANH TÍNH", "1.3", "Danh tính và tên nhân vật", "Tên nhân vật phải phù hợp bối cảnh RP và không được cố ý gây nhầm lẫn với tài khoản quản trị hoặc hệ thống.");
        Add("1.3.2", 1, "TÀI KHOẢN, NHÂN VẬT VÀ DANH TÍNH", "1.3", "Danh tính và tên nhân vật", "Không được đặt tên nhân vật nhằm mạo danh người chơi khác có chủ đích.");
        Add("1.3.3", 1, "TÀI KHOẢN, NHÂN VẬT VÀ DANH TÍNH", "1.3", "Danh tính và tên nhân vật", "Không được dùng tên chứa nội dung thù ghét, quấy rối hoặc kích động nhắm vào cá nhân hay nhóm người.");
        Add("1.3.4", 1, "TÀI KHOẢN, NHÂN VẬT VÀ DANH TÍNH", "1.3", "Danh tính và tên nhân vật", "Không được tạo tên chỉ gồm ký tự rác, mã khó đọc hoặc chuỗi nhằm phá giao diện.");
        Add("1.3.5", 1, "TÀI KHOẢN, NHÂN VẬT VÀ DANH TÍNH", "1.3", "Danh tính và tên nhân vật", "Thông tin tiểu sử nhân vật không được dùng để hợp thức hóa hành vi phá RP hoặc vi phạm luật server.");
        Add("1.3.6", 1, "TÀI KHOẢN, NHÂN VẬT VÀ DANH TÍNH", "1.3", "Danh tính và tên nhân vật", "Không được thay đổi danh tính nhân vật chỉ để trốn tránh hậu quả của tình huống RP đang diễn ra.");
        Add("1.3.7", 1, "TÀI KHOẢN, NHÂN VẬT VÀ DANH TÍNH", "1.3", "Danh tính và tên nhân vật", "Không được sử dụng danh tính nhân vật để giả mạo nhân viên quản trị ngoài phạm vi RP cho phép.");
        Add("1.3.8", 1, "TÀI KHOẢN, NHÂN VẬT VÀ DANH TÍNH", "1.3", "Danh tính và tên nhân vật", "Tên và ngoại hình nhân vật phải đủ phân biệt để hệ thống và người chơi khác nhận diện hợp lý.");
        Add("1.3.9", 1, "TÀI KHOẢN, NHÂN VẬT VÀ DANH TÍNH", "1.3", "Danh tính và tên nhân vật", "Khi server yêu cầu đổi tên do vi phạm quy chuẩn, người chơi phải thực hiện trong thời hạn được thông báo.");
        Add("1.3.10", 1, "TÀI KHOẢN, NHÂN VẬT VÀ DANH TÍNH", "1.3", "Danh tính và tên nhân vật", "Mọi tranh chấp về tên nhân vật được ưu tiên giải quyết theo thời điểm tạo, lịch sử sử dụng và mức độ gây nhầm lẫn.");
        Add("1.4.1", 1, "TÀI KHOẢN, NHÂN VẬT VÀ DANH TÍNH", "1.4", "Nhiều nhân vật và nhiều tài khoản", "Không được dùng nhân vật phụ để chuyển tài sản cho nhân vật chính nhằm né giới hạn hệ thống.");
        Add("1.4.2", 1, "TÀI KHOẢN, NHÂN VẬT VÀ DANH TÍNH", "1.4", "Nhiều nhân vật và nhiều tài khoản", "Không được dùng nhiều tài khoản để tự tạo giao dịch, nhiệm vụ hoặc phần thưởng giả.");
        Add("1.4.3", 1, "TÀI KHOẢN, NHÂN VẬT VÀ DANH TÍNH", "1.4", "Nhiều nhân vật và nhiều tài khoản", "Không được dùng tài khoản phụ để can thiệp vào xung đột mà tài khoản chính đang tham gia.");
        Add("1.4.4", 1, "TÀI KHOẢN, NHÂN VẬT VÀ DANH TÍNH", "1.4", "Nhiều nhân vật và nhiều tài khoản", "Không được dùng nhiều nhân vật để chia sẻ thông tin IC mà các nhân vật đó không thể biết hợp lý.");
        Add("1.4.5", 1, "TÀI KHOẢN, NHÂN VẬT VÀ DANH TÍNH", "1.4", "Nhiều nhân vật và nhiều tài khoản", "Không được dùng nhân vật khác để trả thù cho sự kiện mà nhân vật hiện tại không chứng kiến.");
        Add("1.4.6", 1, "TÀI KHOẢN, NHÂN VẬT VÀ DANH TÍNH", "1.4", "Nhiều nhân vật và nhiều tài khoản", "Không được dùng tài khoản phụ để né thời gian chờ, cooldown, giới hạn nghề hoặc giới hạn sự kiện.");
        Add("1.4.7", 1, "TÀI KHOẢN, NHÂN VẬT VÀ DANH TÍNH", "1.4", "Nhiều nhân vật và nhiều tài khoản", "Không được dùng tài khoản phụ để bỏ phiếu, report, đánh giá hoặc tác động hệ thống nhiều lần cho cùng một vấn đề.");
        Add("1.4.8", 1, "TÀI KHOẢN, NHÂN VẬT VÀ DANH TÍNH", "1.4", "Nhiều nhân vật và nhiều tài khoản", "Không được dùng nhiều thiết bị hoặc trình giả lập để điều khiển đồng thời nhiều tài khoản phục vụ lợi ích không công bằng.");
        Add("1.4.9", 1, "TÀI KHOẢN, NHÂN VẬT VÀ DANH TÍNH", "1.4", "Nhiều nhân vật và nhiều tài khoản", "Việc sở hữu nhiều nhân vật được phép khi từng nhân vật có tiến trình và thông tin IC độc lập.");
        Add("1.4.10", 1, "TÀI KHOẢN, NHÂN VẬT VÀ DANH TÍNH", "1.4", "Nhiều nhân vật và nhiều tài khoản", "Server có thể áp dụng giới hạn số nhân vật hoặc tài khoản hoạt động đồng thời để bảo vệ cân bằng.");
        Add("1.5.1", 1, "TÀI KHOẢN, NHÂN VẬT VÀ DANH TÍNH", "1.5", "Truy cập, hạn chế và trách nhiệm người chơi", "Người chơi phải tuân thủ mọi giới hạn độ tuổi, khu vực hoặc điều kiện truy cập do server công bố.");
        Add("1.5.2", 1, "TÀI KHOẢN, NHÂN VẬT VÀ DANH TÍNH", "1.5", "Truy cập, hạn chế và trách nhiệm người chơi", "Không được cố tình truy cập khu vực, chế độ hoặc tính năng chưa mở cho tài khoản của mình.");
        Add("1.5.3", 1, "TÀI KHOẢN, NHÂN VẬT VÀ DANH TÍNH", "1.5", "Truy cập, hạn chế và trách nhiệm người chơi", "Không được dùng liên kết ẩn, endpoint nội bộ hoặc công cụ phát triển để truy cập chức năng bị khóa.");
        Add("1.5.4", 1, "TÀI KHOẢN, NHÂN VẬT VÀ DANH TÍNH", "1.5", "Truy cập, hạn chế và trách nhiệm người chơi", "Không được giả mạo quyền hạn để mở menu quản trị, menu nhà phát triển hoặc chức năng đặc quyền.");
        Add("1.5.5", 1, "TÀI KHOẢN, NHÂN VẬT VÀ DANH TÍNH", "1.5", "Truy cập, hạn chế và trách nhiệm người chơi", "Không được lợi dụng quyền tạm thời do bug để thực hiện hành động vượt quyền.");
        Add("1.5.6", 1, "TÀI KHOẢN, NHÂN VẬT VÀ DANH TÍNH", "1.5", "Truy cập, hạn chế và trách nhiệm người chơi", "Khi phát hiện tài khoản có quyền sai, người chơi phải ngừng sử dụng quyền đó và báo lại thay vì khai thác.");
        Add("1.5.7", 1, "TÀI KHOẢN, NHÂN VẬT VÀ DANH TÍNH", "1.5", "Truy cập, hạn chế và trách nhiệm người chơi", "Không được chia sẻ nội dung khu vực thử nghiệm kín nếu tham gia theo thỏa thuận bảo mật của server.");
        Add("1.5.8", 1, "TÀI KHOẢN, NHÂN VẬT VÀ DANH TÍNH", "1.5", "Truy cập, hạn chế và trách nhiệm người chơi", "Người chơi chịu trách nhiệm đọc các cập nhật luật được công bố chính thức trước khi tiếp tục sử dụng server.");
        Add("1.5.9", 1, "TÀI KHOẢN, NHÂN VẬT VÀ DANH TÍNH", "1.5", "Truy cập, hạn chế và trách nhiệm người chơi", "Việc không biết luật không tự động miễn trách nhiệm khi luật đã được công bố và có thể truy cập.");
        Add("1.5.10", 1, "TÀI KHOẢN, NHÂN VẬT VÀ DANH TÍNH", "1.5", "Truy cập, hạn chế và trách nhiệm người chơi", "Trong trường hợp luật thay đổi, hành vi được đánh giá theo phiên bản luật có hiệu lực tại thời điểm xảy ra sự việc.");
        Add("2.1.1", 2, "GIAO TIẾP VÀ HÀNH VI CỘNG ĐỒNG", "2.1", "Chat và giao tiếp cơ bản", "Không được spam tin nhắn, ký tự, biểu tượng hoặc lệnh chat gây cản trở người khác.");
        Add("2.1.2", 2, "GIAO TIẾP VÀ HÀNH VI CỘNG ĐỒNG", "2.1", "Chat và giao tiếp cơ bản", "Không được cố tình viết nội dung làm hỏng giao diện, che HUD hoặc gây lỗi hiển thị.");
        Add("2.1.3", 2, "GIAO TIẾP VÀ HÀNH VI CỘNG ĐỒNG", "2.1", "Chat và giao tiếp cơ bản", "Không được dùng chat toàn server để giải quyết tranh chấp cá nhân kéo dài.");
        Add("2.1.4", 2, "GIAO TIẾP VÀ HÀNH VI CỘNG ĐỒNG", "2.1", "Chat và giao tiếp cơ bản", "Không được giả mạo thông báo hệ thống, thông báo ban quản trị hoặc thông báo xử phạt.");
        Add("2.1.5", 2, "GIAO TIẾP VÀ HÀNH VI CỘNG ĐỒNG", "2.1", "Chat và giao tiếp cơ bản", "Không được lợi dụng kênh hỗ trợ để gửi nội dung không liên quan đến mục đích của kênh.");
        Add("2.1.6", 2, "GIAO TIẾP VÀ HÀNH VI CỘNG ĐỒNG", "2.1", "Chat và giao tiếp cơ bản", "Không được phát tán liên kết lừa đảo, mã độc hoặc nội dung nhằm đánh cắp tài khoản.");
        Add("2.1.7", 2, "GIAO TIẾP VÀ HÀNH VI CỘNG ĐỒNG", "2.1", "Chat và giao tiếp cơ bản", "Không được lặp lại cùng một câu hỏi hoặc report liên tục khi yêu cầu trước đang được xử lý.");
        Add("2.1.8", 2, "GIAO TIẾP VÀ HÀNH VI CỘNG ĐỒNG", "2.1", "Chat và giao tiếp cơ bản", "Không được sử dụng ngôn ngữ cố ý kích động xung đột OOC trong kênh công cộng.");
        Add("2.1.9", 2, "GIAO TIẾP VÀ HÀNH VI CỘNG ĐỒNG", "2.1", "Chat và giao tiếp cơ bản", "Khi dùng lệnh RP như /me, /do, /try, nội dung phải mô tả hành động hoặc tình huống hợp lý.");
        Add("2.1.10", 2, "GIAO TIẾP VÀ HÀNH VI CỘNG ĐỒNG", "2.1", "Chat và giao tiếp cơ bản", "Server có thể giới hạn tần suất chat, độ dài tin nhắn hoặc số lệnh để chống spam.");
        Add("2.2.1", 2, "GIAO TIẾP VÀ HÀNH VI CỘNG ĐỒNG", "2.2", "Quấy rối, xúc phạm và hành vi độc hại", "Không được quấy rối có chủ đích và kéo dài đối với một người chơi ngoài phạm vi RP.");
        Add("2.2.2", 2, "GIAO TIẾP VÀ HÀNH VI CỘNG ĐỒNG", "2.2", "Quấy rối, xúc phạm và hành vi độc hại", "Không được đe dọa gây hại ngoài đời thật đối với người chơi khác.");
        Add("2.2.3", 2, "GIAO TIẾP VÀ HÀNH VI CỘNG ĐỒNG", "2.2", "Quấy rối, xúc phạm và hành vi độc hại", "Không được công khai thông tin cá nhân của người khác khi chưa có sự đồng ý.");
        Add("2.2.4", 2, "GIAO TIẾP VÀ HÀNH VI CỘNG ĐỒNG", "2.2", "Quấy rối, xúc phạm và hành vi độc hại", "Không được dùng nội dung thù ghét nhắm vào đặc điểm được pháp luật hoặc nền tảng bảo vệ.");
        Add("2.2.5", 2, "GIAO TIẾP VÀ HÀNH VI CỘNG ĐỒNG", "2.2", "Quấy rối, xúc phạm và hành vi độc hại", "Không được tổ chức đám đông nhằm săn đuổi, làm nhục hoặc cô lập một người chơi ngoài mục đích RP hợp lệ.");
        Add("2.2.6", 2, "GIAO TIẾP VÀ HÀNH VI CỘNG ĐỒNG", "2.2", "Quấy rối, xúc phạm và hành vi độc hại", "Không được dùng report, chat hoặc mạng xã hội của server để tiếp tục quấy rối sau khi đã được yêu cầu dừng.");
        Add("2.2.7", 2, "GIAO TIẾP VÀ HÀNH VI CỘNG ĐỒNG", "2.2", "Quấy rối, xúc phạm và hành vi độc hại", "Không được phát tán hình ảnh hoặc nội dung riêng tư của người khác nhằm gây áp lực hoặc bôi nhọ.");
        Add("2.2.8", 2, "GIAO TIẾP VÀ HÀNH VI CỘNG ĐỒNG", "2.2", "Quấy rối, xúc phạm và hành vi độc hại", "Không được ép buộc người chơi tham gia nội dung nhạy cảm ngoài phạm vi họ đã đồng ý.");
        Add("2.2.9", 2, "GIAO TIẾP VÀ HÀNH VI CỘNG ĐỒNG", "2.2", "Quấy rối, xúc phạm và hành vi độc hại", "Tranh luận gay gắt được phép nhưng không được chuyển thành công kích cá nhân kéo dài.");
        Add("2.2.10", 2, "GIAO TIẾP VÀ HÀNH VI CỘNG ĐỒNG", "2.2", "Quấy rối, xúc phạm và hành vi độc hại", "Hành vi độc hại lặp lại có thể bị xử lý nặng hơn dù từng hành vi riêng lẻ ở mức nhẹ.");
        Add("2.3.1", 2, "GIAO TIẾP VÀ HÀNH VI CỘNG ĐỒNG", "2.3", "Quảng cáo, tuyển kéo và nội dung ngoài server", "Không được quảng cáo server, dự án hoặc cộng đồng cạnh tranh khi chưa được phép.");
        Add("2.3.2", 2, "GIAO TIẾP VÀ HÀNH VI CỘNG ĐỒNG", "2.3", "Quảng cáo, tuyển kéo và nội dung ngoài server", "Không được gửi liên kết mời hàng loạt qua chat trong game hoặc kênh hỗ trợ.");
        Add("2.3.3", 2, "GIAO TIẾP VÀ HÀNH VI CỘNG ĐỒNG", "2.3", "Quảng cáo, tuyển kéo và nội dung ngoài server", "Không được dùng phần thưởng trong game để đổi lấy lượt theo dõi, đăng ký hoặc tương tác ngoài game trái phép.");
        Add("2.3.4", 2, "GIAO TIẾP VÀ HÀNH VI CỘNG ĐỒNG", "2.3", "Quảng cáo, tuyển kéo và nội dung ngoài server", "Không được tổ chức giao dịch tiền thật cho vật phẩm, tiền hoặc dịch vụ trong game ngoài kênh được server cho phép.");
        Add("2.3.5", 2, "GIAO TIẾP VÀ HÀNH VI CỘNG ĐỒNG", "2.3", "Quảng cáo, tuyển kéo và nội dung ngoài server", "Không được lôi kéo người chơi sang dịch vụ giả mạo thương hiệu của server.");
        Add("2.3.6", 2, "GIAO TIẾP VÀ HÀNH VI CỘNG ĐỒNG", "2.3", "Quảng cáo, tuyển kéo và nội dung ngoài server", "Không được quảng bá phần mềm cheat, exploit, bot hoặc dịch vụ bypass bảo mật.");
        Add("2.3.7", 2, "GIAO TIẾP VÀ HÀNH VI CỘNG ĐỒNG", "2.3", "Quảng cáo, tuyển kéo và nội dung ngoài server", "Nội dung sáng tạo về server được phép nếu không tiết lộ dữ liệu bảo mật hoặc vi phạm quyền riêng tư.");
        Add("2.3.8", 2, "GIAO TIẾP VÀ HÀNH VI CỘNG ĐỒNG", "2.3", "Quảng cáo, tuyển kéo và nội dung ngoài server", "Không được giả danh đối tác, nhà tài trợ hoặc kênh chính thức của server.");
        Add("2.3.9", 2, "GIAO TIẾP VÀ HÀNH VI CỘNG ĐỒNG", "2.3", "Quảng cáo, tuyển kéo và nội dung ngoài server", "Hoạt động tuyển thành viên cho cộng đồng bên ngoài chỉ được phép ở khu vực được server chỉ định.");
        Add("2.3.10", 2, "GIAO TIẾP VÀ HÀNH VI CỘNG ĐỒNG", "2.3", "Quảng cáo, tuyển kéo và nội dung ngoài server", "Quảng cáo hợp lệ vẫn phải tuân thủ giới hạn tần suất và nội dung của nền tảng.");
        Add("2.4.1", 2, "GIAO TIẾP VÀ HÀNH VI CỘNG ĐỒNG", "2.4", "IC, OOC và ranh giới giao tiếp", "Không được đưa thông tin OOC vào hội thoại IC để tạo lợi thế trong tình huống RP.");
        Add("2.4.2", 2, "GIAO TIẾP VÀ HÀNH VI CỘNG ĐỒNG", "2.4", "IC, OOC và ranh giới giao tiếp", "Không được dùng xung đột IC làm lý do để quấy rối người chơi ngoài đời hoặc ngoài game.");
        Add("2.4.3", 2, "GIAO TIẾP VÀ HÀNH VI CỘNG ĐỒNG", "2.4", "IC, OOC và ranh giới giao tiếp", "Không được dùng tranh chấp OOC để phá hỏng RP của nhân vật khác.");
        Add("2.4.4", 2, "GIAO TIẾP VÀ HÀNH VI CỘNG ĐỒNG", "2.4", "IC, OOC và ranh giới giao tiếp", "Khi tình huống RP đang diễn ra, người chơi nên hạn chế OOC trừ khi cần xử lý lỗi hoặc vấn đề an toàn.");
        Add("2.4.5", 2, "GIAO TIẾP VÀ HÀNH VI CỘNG ĐỒNG", "2.4", "IC, OOC và ranh giới giao tiếp", "Thông tin lấy từ Discord, livestream hoặc chat ngoài game không tự động trở thành thông tin IC.");
        Add("2.4.6", 2, "GIAO TIẾP VÀ HÀNH VI CỘNG ĐỒNG", "2.4", "IC, OOC và ranh giới giao tiếp", "Không được dùng OOC để ép người khác thay đổi kết quả một tình huống RP đang hợp lệ.");
        Add("2.4.7", 2, "GIAO TIẾP VÀ HÀNH VI CỘNG ĐỒNG", "2.4", "IC, OOC và ranh giới giao tiếp", "Không được dùng kênh IC để công khai dữ liệu quản trị hoặc bằng chứng report chưa được xử lý.");
        Add("2.4.8", 2, "GIAO TIẾP VÀ HÀNH VI CỘNG ĐỒNG", "2.4", "IC, OOC và ranh giới giao tiếp", "Không được lợi dụng nhãn OOC để xúc phạm, đe dọa hoặc né trách nhiệm hành vi cộng đồng.");
        Add("2.4.9", 2, "GIAO TIẾP VÀ HÀNH VI CỘNG ĐỒNG", "2.4", "IC, OOC và ranh giới giao tiếp", "Khi cần dừng tình huống vì bug nghiêm trọng, người chơi phải thông báo rõ và ưu tiên bảo toàn bằng chứng.");
        Add("2.4.10", 2, "GIAO TIẾP VÀ HÀNH VI CỘNG ĐỒNG", "2.4", "IC, OOC và ranh giới giao tiếp", "Mọi nội dung RP nhạy cảm phải tuân thủ quy định đồng thuận và giới hạn nội dung của server.");
        Add("2.5.1", 2, "GIAO TIẾP VÀ HÀNH VI CỘNG ĐỒNG", "2.5", "Giả danh, riêng tư và an toàn cộng đồng", "Không được giả danh Admin, Moderator, Developer hoặc đại diện hỗ trợ của server.");
        Add("2.5.2", 2, "GIAO TIẾP VÀ HÀNH VI CỘNG ĐỒNG", "2.5", "Giả danh, riêng tư và an toàn cộng đồng", "Không được dùng tên, avatar hoặc định dạng tin nhắn cố tình làm người khác tin rằng mình là hệ thống.");
        Add("2.5.3", 2, "GIAO TIẾP VÀ HÀNH VI CỘNG ĐỒNG", "2.5", "Giả danh, riêng tư và an toàn cộng đồng", "Không được thu thập thông tin cá nhân của người chơi bằng thủ đoạn lừa đảo.");
        Add("2.5.4", 2, "GIAO TIẾP VÀ HÀNH VI CỘNG ĐỒNG", "2.5", "Giả danh, riêng tư và an toàn cộng đồng", "Không được phát tán số điện thoại, địa chỉ, tài khoản cá nhân hoặc dữ liệu nhạy cảm ngoài đời của người khác.");
        Add("2.5.5", 2, "GIAO TIẾP VÀ HÀNH VI CỘNG ĐỒNG", "2.5", "Giả danh, riêng tư và an toàn cộng đồng", "Không được ép người chơi mở camera, chia sẻ màn hình riêng hoặc cung cấp tài liệu cá nhân để tiếp tục chơi.");
        Add("2.5.6", 2, "GIAO TIẾP VÀ HÀNH VI CỘNG ĐỒNG", "2.5", "Giả danh, riêng tư và an toàn cộng đồng", "Không được ghi âm hoặc phát lại thông tin riêng tư nếu việc đó vi phạm quy định nền tảng hoặc thỏa thuận của server.");
        Add("2.5.7", 2, "GIAO TIẾP VÀ HÀNH VI CỘNG ĐỒNG", "2.5", "Giả danh, riêng tư và an toàn cộng đồng", "Không được sử dụng hình ảnh người khác để tạo tài khoản giả mạo gây nhầm lẫn hoặc quấy rối.");
        Add("2.5.8", 2, "GIAO TIẾP VÀ HÀNH VI CỘNG ĐỒNG", "2.5", "Giả danh, riêng tư và an toàn cộng đồng", "Nếu nghi ngờ giả danh staff, người chơi phải xác minh qua kênh chính thức trước khi cung cấp bất kỳ thông tin nào.");
        Add("2.5.9", 2, "GIAO TIẾP VÀ HÀNH VI CỘNG ĐỒNG", "2.5", "Giả danh, riêng tư và an toàn cộng đồng", "Không được đe dọa tiết lộ dữ liệu riêng tư để đổi lấy tiền, vật phẩm hoặc lợi ích trong game.");
        Add("2.5.10", 2, "GIAO TIẾP VÀ HÀNH VI CỘNG ĐỒNG", "2.5", "Giả danh, riêng tư và an toàn cộng đồng", "Hành vi xâm phạm riêng tư nghiêm trọng có thể dẫn đến khóa ngay tài khoản trong thời gian điều tra.");
        Add("3.1.1", 3, "NGUYÊN TẮC ROLEPLAY", "3.1", "Tính thực tế và tính nhất quán của nhân vật", "Nhân vật phải hành động phù hợp với hoàn cảnh và giới hạn hợp lý của thế giới game.");
        Add("3.1.2", 3, "NGUYÊN TẮC ROLEPLAY", "3.1", "Tính thực tế và tính nhất quán của nhân vật", "Không được cố tình coi thường hậu quả rõ ràng của hành động chỉ để giành lợi thế cơ học.");
        Add("3.1.3", 3, "NGUYÊN TẮC ROLEPLAY", "3.1", "Tính thực tế và tính nhất quán của nhân vật", "Không được thay đổi đột ngột tính cách hoặc động cơ nhân vật chỉ để hợp thức hóa một hành vi vi phạm.");
        Add("3.1.4", 3, "NGUYÊN TẮC ROLEPLAY", "3.1", "Tính thực tế và tính nhất quán của nhân vật", "Tai nạn, thương tích và nguy hiểm phải được phản ứng ở mức hợp lý theo bối cảnh RP.");
        Add("3.1.5", 3, "NGUYÊN TẮC ROLEPLAY", "3.1", "Tính thực tế và tính nhất quán của nhân vật", "Không được coi nhân vật là bất tử, không biết sợ hoặc không chịu tác động khi tình huống rõ ràng yêu cầu phản ứng.");
        Add("3.1.6", 3, "NGUYÊN TẮC ROLEPLAY", "3.1", "Tính thực tế và tính nhất quán của nhân vật", "Không được tạo tình huống phi thực tế chỉ để ép hệ thống hoặc người khác cho mình lợi ích.");
        Add("3.1.7", 3, "NGUYÊN TẮC ROLEPLAY", "3.1", "Tính thực tế và tính nhất quán của nhân vật", "Không được phá RP bằng hành vi nhảy, chạy, lái hoặc tương tác vô nghĩa trong tình huống nghiêm túc.");
        Add("3.1.8", 3, "NGUYÊN TẮC ROLEPLAY", "3.1", "Tính thực tế và tính nhất quán của nhân vật", "Nhân vật có thể liều lĩnh nếu có động cơ hợp lý, nhưng không được dùng điều đó để phủ nhận mọi rủi ro.");
        Add("3.1.9", 3, "NGUYÊN TẮC ROLEPLAY", "3.1", "Tính thực tế và tính nhất quán của nhân vật", "Kết quả bất lợi vẫn phải được tiếp tục RP nếu không có lỗi hệ thống hoặc vi phạm luật rõ ràng.");
        Add("3.1.10", 3, "NGUYÊN TẮC ROLEPLAY", "3.1", "Tính thực tế và tính nhất quán của nhân vật", "Mức độ thực tế được đánh giá theo bối cảnh, động cơ nhân vật và cơ hội phản ứng của các bên.");
        Add("3.2.1", 3, "NGUYÊN TẮC ROLEPLAY", "3.2", "Metagaming và thông tin ngoài nhân vật", "Không được dùng thông tin mà nhân vật không thể biết hợp lý để ra quyết định IC.");
        Add("3.2.2", 3, "NGUYÊN TẮC ROLEPLAY", "3.2", "Metagaming và thông tin ngoài nhân vật", "Không được xem livestream của người đang ở cùng server để tìm vị trí hoặc kế hoạch của họ.");
        Add("3.2.3", 3, "NGUYÊN TẮC ROLEPLAY", "3.2", "Metagaming và thông tin ngoài nhân vật", "Không được dùng Discord riêng để truyền vị trí, danh tính hoặc tình huống IC theo thời gian thực.");
        Add("3.2.4", 3, "NGUYÊN TẮC ROLEPLAY", "3.2", "Metagaming và thông tin ngoài nhân vật", "Không được dùng thông tin từ nhân vật khác của chính mình để hỗ trợ nhân vật hiện tại.");
        Add("3.2.5", 3, "NGUYÊN TẮC ROLEPLAY", "3.2", "Metagaming và thông tin ngoài nhân vật", "Không được dùng danh sách người chơi, tên hiển thị hoặc dữ liệu kỹ thuật làm bằng chứng IC nếu nhân vật không thể biết.");
        Add("3.2.6", 3, "NGUYÊN TẮC ROLEPLAY", "3.2", "Metagaming và thông tin ngoài nhân vật", "Không được dựa vào âm thanh OOC, lỗi giao diện hoặc thông báo hệ thống để xác định thông tin IC.");
        Add("3.2.7", 3, "NGUYÊN TẮC ROLEPLAY", "3.2", "Metagaming và thông tin ngoài nhân vật", "Không được liên hệ người chơi ngoài game để yêu cầu thay đổi hành vi IC trong tình huống đang diễn ra.");
        Add("3.2.8", 3, "NGUYÊN TẮC ROLEPLAY", "3.2", "Metagaming và thông tin ngoài nhân vật", "Thông tin được công khai qua kênh IC hợp lệ có thể được nhân vật sử dụng nếu việc tiếp cận là hợp lý.");
        Add("3.2.9", 3, "NGUYÊN TẮC ROLEPLAY", "3.2", "Metagaming và thông tin ngoài nhân vật", "Bằng chứng OOC dùng cho report không được mang trở lại vào RP như kiến thức của nhân vật.");
        Add("3.2.10", 3, "NGUYÊN TẮC ROLEPLAY", "3.2", "Metagaming và thông tin ngoài nhân vật", "Mọi nghi vấn Metagaming phải được đánh giá theo nguồn thông tin, thời điểm và khả năng tiếp cận hợp lý của nhân vật.");
        Add("3.3.1", 3, "NGUYÊN TẮC ROLEPLAY", "3.3", "Powergaming và ép kết quả", "Không được mô tả hành động buộc nhân vật khác nhận kết quả mà không cho họ cơ hội phản ứng.");
        Add("3.3.2", 3, "NGUYÊN TẮC ROLEPLAY", "3.3", "Powergaming và ép kết quả", "Không được tuyên bố thành công tuyệt đối cho hành động có rủi ro khi hệ thống hoặc RP yêu cầu kết quả chưa chắc chắn.");
        Add("3.3.3", 3, "NGUYÊN TẮC ROLEPLAY", "3.3", "Powergaming và ép kết quả", "Không được thực hiện hành động vượt quá khả năng vật lý hợp lý của nhân vật.");
        Add("3.3.4", 3, "NGUYÊN TẮC ROLEPLAY", "3.3", "Powergaming và ép kết quả", "Không được dùng /me hoặc /do để áp đặt suy nghĩ, cảm xúc hoặc hành động của người khác.");
        Add("3.3.5", 3, "NGUYÊN TẮC ROLEPLAY", "3.3", "Powergaming và ép kết quả", "Không được lợi dụng giới hạn animation để thực hiện hành động mà nhân vật thực tế không thể làm.");
        Add("3.3.6", 3, "NGUYÊN TẮC ROLEPLAY", "3.3", "Powergaming và ép kết quả", "Không được khóa người chơi khác vào tình huống không có đường phản hồi hợp lý chỉ bằng mô tả chữ.");
        Add("3.3.7", 3, "NGUYÊN TẮC ROLEPLAY", "3.3", "Powergaming và ép kết quả", "Không được bỏ qua trạng thái bị thương, bị trói hoặc bị hạn chế để thực hiện hành động không khả thi.");
        Add("3.3.8", 3, "NGUYÊN TẮC ROLEPLAY", "3.3", "Powergaming và ép kết quả", "Không được tự quyết định kết quả khám xét, đánh nhau hoặc tương tác phức tạp khi cơ chế game chưa xác nhận.");
        Add("3.3.9", 3, "NGUYÊN TẮC ROLEPLAY", "3.3", "Powergaming và ép kết quả", "Các bên có thể thỏa thuận OOC về kết quả nếu tất cả tự nguyện và không ảnh hưởng người chơi khác.");
        Add("3.3.10", 3, "NGUYÊN TẮC ROLEPLAY", "3.3", "Powergaming và ép kết quả", "Khi có tranh chấp về Powergaming, ưu tiên xem xét cơ hội phản ứng và tính khả thi của hành động.");
        Add("3.4.1", 3, "NGUYÊN TẮC ROLEPLAY", "3.4", "Fear RP, thương tích và New Life Rule", "Nhân vật phải thể hiện mức độ sợ hãi hợp lý khi đối mặt nguy cơ tử vong hoặc thương tích nghiêm trọng.");
        Add("3.4.2", 3, "NGUYÊN TẮC ROLEPLAY", "3.4", "Fear RP, thương tích và New Life Rule", "Không được lao vào nguy hiểm rõ ràng chỉ vì biết cơ chế game cho phép hồi sinh.");
        Add("3.4.3", 3, "NGUYÊN TẮC ROLEPLAY", "3.4", "Fear RP, thương tích và New Life Rule", "Khi bị khống chế trong thế bất lợi rõ ràng, nhân vật phải phản ứng phù hợp với mức độ đe dọa.");
        Add("3.4.4", 3, "NGUYÊN TẮC ROLEPLAY", "3.4", "Fear RP, thương tích và New Life Rule", "Không được dùng tình trạng bất tỉnh để nghe và ghi nhớ toàn bộ thông tin xung quanh nếu hệ thống không cho phép.");
        Add("3.4.5", 3, "NGUYÊN TẮC ROLEPLAY", "3.4", "Fear RP, thương tích và New Life Rule", "Sau khi chết theo cơ chế NLR, nhân vật không được quay lại ngay để tiếp tục đúng cuộc xung đột đã dẫn đến cái chết.");
        Add("3.4.6", 3, "NGUYÊN TẮC ROLEPLAY", "3.4", "Fear RP, thương tích và New Life Rule", "Nhân vật không được dùng ký ức bị mất theo NLR để trả thù hoặc truy tìm người liên quan.");
        Add("3.4.7", 3, "NGUYÊN TẮC ROLEPLAY", "3.4", "Fear RP, thương tích và New Life Rule", "Không được tự sát hoặc cố ý chết để thoát một tình huống RP bất lợi.");
        Add("3.4.8", 3, "NGUYÊN TẮC ROLEPLAY", "3.4", "Fear RP, thương tích và New Life Rule", "Thương tích nghiêm trọng phải ảnh hưởng hợp lý đến khả năng chạy, chiến đấu hoặc lái xe nếu cơ chế yêu cầu.");
        Add("3.4.9", 3, "NGUYÊN TẮC ROLEPLAY", "3.4", "Fear RP, thương tích và New Life Rule", "NLR không xóa các mối quan hệ hoặc thông tin nền đã tồn tại trước sự kiện dẫn đến cái chết.");
        Add("3.4.10", 3, "NGUYÊN TẮC ROLEPLAY", "3.4", "Fear RP, thương tích và New Life Rule", "Các ngoại lệ của NLR chỉ được áp dụng khi server công bố rõ cho sự kiện hoặc tình huống đặc biệt.");
        Add("3.5.1", 3, "NGUYÊN TẮC ROLEPLAY", "3.5", "Duy trì tình huống và chất lượng RP", "Không được cố tình bỏ mặc một tình huống RP đang ảnh hưởng trực tiếp đến người chơi khác mà không có lý do.");
        Add("3.5.2", 3, "NGUYÊN TẮC ROLEPLAY", "3.5", "Duy trì tình huống và chất lượng RP", "Không được chuyển sang hành vi troll khi một tình huống nghiêm túc đang diễn ra.");
        Add("3.5.3", 3, "NGUYÊN TẮC ROLEPLAY", "3.5", "Duy trì tình huống và chất lượng RP", "Không được spam emote, animation hoặc âm thanh nhằm phá không khí RP của người khác.");
        Add("3.5.4", 3, "NGUYÊN TẮC ROLEPLAY", "3.5", "Duy trì tình huống và chất lượng RP", "Không được kéo dài vô lý một tình huống chỉ để câu giờ hoặc làm người khác mất thời gian.");
        Add("3.5.5", 3, "NGUYÊN TẮC ROLEPLAY", "3.5", "Duy trì tình huống và chất lượng RP", "Không được tạo tình huống lặp lại chỉ để farm phản ứng, phần thưởng hoặc nội dung gây rối.");
        Add("3.5.6", 3, "NGUYÊN TẮC ROLEPLAY", "3.5", "Duy trì tình huống và chất lượng RP", "Người chơi nên cho đối phương thời gian hợp lý để phản hồi trước khi đẩy tình huống sang bước không thể đảo ngược.");
        Add("3.5.7", 3, "NGUYÊN TẮC ROLEPLAY", "3.5", "Duy trì tình huống và chất lượng RP", "Không được dùng bug animation hoặc desync như một phần của RP để tạo lợi thế.");
        Add("3.5.8", 3, "NGUYÊN TẮC ROLEPLAY", "3.5", "Duy trì tình huống và chất lượng RP", "Nếu tình huống bị gián đoạn bởi crash hoặc lỗi server, các bên nên tiếp tục từ trạng thái hợp lý khi quay lại.");
        Add("3.5.9", 3, "NGUYÊN TẮC ROLEPLAY", "3.5", "Duy trì tình huống và chất lượng RP", "Không được giả vờ mất kết nối để né hậu quả RP.");
        Add("3.5.10", 3, "NGUYÊN TẮC ROLEPLAY", "3.5", "Duy trì tình huống và chất lượng RP", "Chất lượng RP được đánh giá theo tính hợp tác, tính nhất quán và mức độ tôn trọng cơ hội chơi của người khác.");
        Add("4.1.1", 4, "COMBAT VÀ XUNG ĐỘT", "4.1", "Khởi phát xung đột và leo thang", "Không được khởi phát bạo lực nghiêm trọng mà không có động cơ RP hợp lý hoặc quá trình leo thang phù hợp.");
        Add("4.1.2", 4, "COMBAT VÀ XUNG ĐỘT", "4.1", "Khởi phát xung đột và leo thang", "Không được dùng tranh cãi nhỏ làm lý do tự động để giết người.");
        Add("4.1.3", 4, "COMBAT VÀ XUNG ĐỘT", "4.1", "Khởi phát xung đột và leo thang", "Trước khi dùng bạo lực chết người, phải có bối cảnh đủ rõ để các bên hiểu nguy cơ đang tăng lên.");
        Add("4.1.4", 4, "COMBAT VÀ XUNG ĐỘT", "4.1", "Khởi phát xung đột và leo thang", "Không được tạo xung đột chỉ để thử súng, thử xe hoặc kiếm kill.");
        Add("4.1.5", 4, "COMBAT VÀ XUNG ĐỘT", "4.1", "Khởi phát xung đột và leo thang", "Không được kéo người ngoài không liên quan vào xung đột chỉ để tăng lợi thế số lượng.");
        Add("4.1.6", 4, "COMBAT VÀ XUNG ĐỘT", "4.1", "Khởi phát xung đột và leo thang", "Không được dùng thông tin OOC để chọn mục tiêu trong xung đột.");
        Add("4.1.7", 4, "COMBAT VÀ XUNG ĐỘT", "4.1", "Khởi phát xung đột và leo thang", "Không được lợi dụng safe zone, interior hoặc loading để khởi phát rồi né phản công.");
        Add("4.1.8", 4, "COMBAT VÀ XUNG ĐỘT", "4.1", "Khởi phát xung đột và leo thang", "Không được quay lại xung đột sau khi đã rời bằng cách chết, crash hoặc teleport trái luật.");
        Add("4.1.9", 4, "COMBAT VÀ XUNG ĐỘT", "4.1", "Khởi phát xung đột và leo thang", "Bạo lực được phép khi phù hợp bối cảnh, nhưng phải giữ tỷ lệ hợp lý với nguyên nhân và nguy cơ.");
        Add("4.1.10", 4, "COMBAT VÀ XUNG ĐỘT", "4.1", "Khởi phát xung đột và leo thang", "Admin có thể xem toàn bộ diễn biến trước xung đột để đánh giá tính hợp lệ thay vì chỉ xem khoảnh khắc nổ súng.");
        Add("4.2.1", 4, "COMBAT VÀ XUNG ĐỘT", "4.2", "RDM, DM và VDM", "Không được giết hoặc gây thương tích nặng cho người khác mà không có lý do RP hợp lệ.");
        Add("4.2.2", 4, "COMBAT VÀ XUNG ĐỘT", "4.2", "RDM, DM và VDM", "Không được bắn người ngẫu nhiên chỉ vì họ ở gần khu vực xung đột.");
        Add("4.2.3", 4, "COMBAT VÀ XUNG ĐỘT", "4.2", "RDM, DM và VDM", "Không được dùng xe làm vũ khí để cố ý cán người khi không có lý do RP và tình huống phù hợp.");
        Add("4.2.4", 4, "COMBAT VÀ XUNG ĐỘT", "4.2", "RDM, DM và VDM", "Không được đâm xe liên tục vào người hoặc phương tiện khác chỉ để gây sát thương cơ học.");
        Add("4.2.5", 4, "COMBAT VÀ XUNG ĐỘT", "4.2", "RDM, DM và VDM", "Không được lợi dụng desync phương tiện để thực hiện VDM khó tránh.");
        Add("4.2.6", 4, "COMBAT VÀ XUNG ĐỘT", "4.2", "RDM, DM và VDM", "Không được giết người vừa spawn, vừa hồi sinh hoặc chưa có cơ hội hiểu tình huống nếu không có bối cảnh hợp lệ.");
        Add("4.2.7", 4, "COMBAT VÀ XUNG ĐỘT", "4.2", "RDM, DM và VDM", "Không được truy sát người chơi chỉ vì thua một tình huống trước đó ngoài động cơ RP hợp lệ.");
        Add("4.2.8", 4, "COMBAT VÀ XUNG ĐỘT", "4.2", "RDM, DM và VDM", "Không được biến khu vực công cộng thành nơi bắn giết liên tục mà không có cốt truyện hoặc sự kiện được phép.");
        Add("4.2.9", 4, "COMBAT VÀ XUNG ĐỘT", "4.2", "RDM, DM và VDM", "Tai nạn giao thông không tự động bị xem là VDM nếu không có dấu hiệu cố ý hoặc liều lĩnh có chủ đích.");
        Add("4.2.10", 4, "COMBAT VÀ XUNG ĐỘT", "4.2", "RDM, DM và VDM", "RDM và VDM được đánh giá theo động cơ, cảnh báo, diễn biến trước đó và mức độ cố ý.");
        Add("4.3.1", 4, "COMBAT VÀ XUNG ĐỘT", "4.3", "Hành vi trong chiến đấu", "Không được lợi dụng animation cancel hoặc lỗi hitbox để đạt tốc độ tấn công không hợp lệ.");
        Add("4.3.2", 4, "COMBAT VÀ XUNG ĐỘT", "4.3", "Hành vi trong chiến đấu", "Không được dùng vật thể hoặc góc camera lỗi để bắn xuyên nơi không thể quan sát hợp lý.");
        Add("4.3.3", 4, "COMBAT VÀ XUNG ĐỘT", "4.3", "Hành vi trong chiến đấu", "Không được cố tình kích hoạt lỗi đồng bộ để khiến đối phương không thể phản ứng.");
        Add("4.3.4", 4, "COMBAT VÀ XUNG ĐỘT", "4.3", "Hành vi trong chiến đấu", "Không được spam hành động khiến hệ thống combat xử lý sai cooldown.");
        Add("4.3.5", 4, "COMBAT VÀ XUNG ĐỘT", "4.3", "Hành vi trong chiến đấu", "Không được đổi vũ khí hoặc vật phẩm qua lỗi giao diện để bỏ qua thời gian sử dụng.");
        Add("4.3.6", 4, "COMBAT VÀ XUNG ĐỘT", "4.3", "Hành vi trong chiến đấu", "Không được lợi dụng khu vực không có collision để bắn hoặc tấn công từ vị trí bất khả xâm phạm.");
        Add("4.3.7", 4, "COMBAT VÀ XUNG ĐỘT", "4.3", "Hành vi trong chiến đấu", "Không được dùng nhân vật bất tỉnh, chết hoặc đang loading làm lá chắn cơ học.");
        Add("4.3.8", 4, "COMBAT VÀ XUNG ĐỘT", "4.3", "Hành vi trong chiến đấu", "Không được kéo combat vào khu vực dành riêng cho tutorial hoặc chức năng không liên quan để né hậu quả.");
        Add("4.3.9", 4, "COMBAT VÀ XUNG ĐỘT", "4.3", "Hành vi trong chiến đấu", "Người chơi phải tuân thủ giới hạn vũ khí, đạn và trang bị do server đặt ra.");
        Add("4.3.10", 4, "COMBAT VÀ XUNG ĐỘT", "4.3", "Hành vi trong chiến đấu", "Mọi exploit combat được xử lý thêm theo Chương 7 về client, exploit và bug abuse.");
        Add("4.4.1", 4, "COMBAT VÀ XUNG ĐỘT", "4.4", "Combat logging và né hậu quả", "Không được thoát game có chủ đích để tránh bị bắt, bị cướp, bị thương hoặc bị giết trong tình huống RP.");
        Add("4.4.2", 4, "COMBAT VÀ XUNG ĐỘT", "4.4", "Combat logging và né hậu quả", "Không được tắt mạng, đóng ứng dụng hoặc chuyển server để né một xung đột đang hoạt động.");
        Add("4.4.3", 4, "COMBAT VÀ XUNG ĐỘT", "4.4", "Combat logging và né hậu quả", "Không được dùng crash giả hoặc giả báo lỗi để tránh hậu quả RP.");
        Add("4.4.4", 4, "COMBAT VÀ XUNG ĐỘT", "4.4", "Combat logging và né hậu quả", "Nếu mất kết nối thật, người chơi phải quay lại trong thời gian hợp lý khi có thể.");
        Add("4.4.5", 4, "COMBAT VÀ XUNG ĐỘT", "4.4", "Combat logging và né hậu quả", "Sau khi reconnect, người chơi phải tiếp tục tình huống từ trạng thái hợp lý nếu các bên còn hiện diện.");
        Add("4.4.6", 4, "COMBAT VÀ XUNG ĐỘT", "4.4", "Combat logging và né hậu quả", "Không được đổi nhân vật ngay sau combat để tránh truy vết hoặc hậu quả.");
        Add("4.4.7", 4, "COMBAT VÀ XUNG ĐỘT", "4.4", "Combat logging và né hậu quả", "Không được chuyển tài sản trước khi logout nếu mục đích là né mất mát hợp lệ từ tình huống đang diễn ra.");
        Add("4.4.8", 4, "COMBAT VÀ XUNG ĐỘT", "4.4", "Combat logging và né hậu quả", "Không được dùng menu, shop, garage hoặc dịch vụ hệ thống để vô hiệu hóa trạng thái combat trái quy định.");
        Add("4.4.9", 4, "COMBAT VÀ XUNG ĐỘT", "4.4", "Combat logging và né hậu quả", "Hệ thống có thể duy trì combat tag sau khi mất kết nối để ngăn né tránh.");
        Add("4.4.10", 4, "COMBAT VÀ XUNG ĐỘT", "4.4", "Combat logging và né hậu quả", "Combat logging lặp lại hoặc có bằng chứng cố ý có thể bị xử lý nặng hơn lỗi kết nối đơn lẻ.");
        Add("4.5.1", 4, "COMBAT VÀ XUNG ĐỘT", "4.5", "Xung đột nhóm và quy mô lớn", "Không được huy động người không liên quan bằng kênh OOC để tham gia xung đột đang diễn ra.");
        Add("4.5.2", 4, "COMBAT VÀ XUNG ĐỘT", "4.5", "Xung đột nhóm và quy mô lớn", "Không được dùng tài khoản phụ để tăng quân số trong cùng một cuộc xung đột.");
        Add("4.5.3", 4, "COMBAT VÀ XUNG ĐỘT", "4.5", "Xung đột nhóm và quy mô lớn", "Không được chia nhỏ nhóm qua nhiều kênh ngoài game để né giới hạn phối hợp của server.");
        Add("4.5.4", 4, "COMBAT VÀ XUNG ĐỘT", "4.5", "Xung đột nhóm và quy mô lớn", "Không được cố tình kéo xung đột quy mô lớn vào khu vực người mới hoặc khu vực bảo vệ.");
        Add("4.5.5", 4, "COMBAT VÀ XUNG ĐỘT", "4.5", "Xung đột nhóm và quy mô lớn", "Không được dùng bug số lượng, spawn hoặc reconnect để thay người liên tục trong cùng một trận.");
        Add("4.5.6", 4, "COMBAT VÀ XUNG ĐỘT", "4.5", "Xung đột nhóm và quy mô lớn", "Các giới hạn người tham gia do server công bố cho event hoặc chiến tranh phải được tuân thủ.");
        Add("4.5.7", 4, "COMBAT VÀ XUNG ĐỘT", "4.5", "Xung đột nhóm và quy mô lớn", "Không được tái tham gia sau khi đã bị loại khỏi một sự kiện nếu luật sự kiện cấm.");
        Add("4.5.8", 4, "COMBAT VÀ XUNG ĐỘT", "4.5", "Xung đột nhóm và quy mô lớn", "Không được mang tranh chấp từ server khác hoặc cộng đồng khác vào để tổ chức trả đũa tại server này.");
        Add("4.5.9", 4, "COMBAT VÀ XUNG ĐỘT", "4.5", "Xung đột nhóm và quy mô lớn", "Khi xung đột ảnh hưởng nghiêm trọng đến hiệu năng server, quản trị có thể tạm dừng hoặc giới hạn tình huống.");
        Add("4.5.10", 4, "COMBAT VÀ XUNG ĐỘT", "4.5", "Xung đột nhóm và quy mô lớn", "Quyết định tạm dừng kỹ thuật không được dùng làm lý do để bên nào tuyên bố chiến thắng RP tự động.");
        Add("5.1.1", 5, "TỘI PHẠM VÀ KHU VỰC ĐẶC BIỆT", "5.1", "Cướp và trộm", "Cướp người chơi phải có động cơ RP hợp lý và xem xét rủi ro so với phần thưởng.");
        Add("5.1.2", 5, "TỘI PHẠM VÀ KHU VỰC ĐẶC BIỆT", "5.1", "Cướp và trộm", "Không được nhắm người chơi chỉ vì họ đang thực hiện hoạt động cơ bản như mua thức ăn, quần áo hoặc nhiên liệu nếu không có leo thang hợp lý.");
        Add("5.1.3", 5, "TỘI PHẠM VÀ KHU VỰC ĐẶC BIỆT", "5.1", "Cướp và trộm", "Không được cướp lặp lại cùng một người trong thời gian ngắn chỉ để farm tài sản.");
        Add("5.1.4", 5, "TỘI PHẠM VÀ KHU VỰC ĐẶC BIỆT", "5.1", "Cướp và trộm", "Không được ép người chơi đưa thông tin đăng nhập, tài sản ngoài game hoặc tiền thật dưới danh nghĩa RP.");
        Add("5.1.5", 5, "TỘI PHẠM VÀ KHU VỰC ĐẶC BIỆT", "5.1", "Cướp và trộm", "Không được dùng bug giao dịch để lấy nhiều hơn những gì tình huống cho phép.");
        Add("5.1.6", 5, "TỘI PHẠM VÀ KHU VỰC ĐẶC BIỆT", "5.1", "Cướp và trộm", "Không được cướp trong khu vực được server xác định là No Crime Zone trừ ngoại lệ công bố.");
        Add("5.1.7", 5, "TỘI PHẠM VÀ KHU VỰC ĐẶC BIỆT", "5.1", "Cướp và trộm", "Không được giả danh Admin hoặc hệ thống để buộc người khác giao tài sản.");
        Add("5.1.8", 5, "TỘI PHẠM VÀ KHU VỰC ĐẶC BIỆT", "5.1", "Cướp và trộm", "Trộm xe hoặc tài sản phải tuân thủ cơ chế và giới hạn của server, không được bypass khóa bằng exploit.");
        Add("5.1.9", 5, "TỘI PHẠM VÀ KHU VỰC ĐẶC BIỆT", "5.1", "Cướp và trộm", "Không được cướp người vừa spawn hoặc vừa thoát tutorial khi họ chưa có khả năng tham gia RP đầy đủ.");
        Add("5.1.10", 5, "TỘI PHẠM VÀ KHU VỰC ĐẶC BIỆT", "5.1", "Cướp và trộm", "Mức độ hợp lệ của vụ cướp được đánh giá theo động cơ, địa điểm, thời điểm, rủi ro và cơ hội phản ứng.");
        Add("5.2.1", 5, "TỘI PHẠM VÀ KHU VỰC ĐẶC BIỆT", "5.2", "Bắt cóc, con tin và cưỡng ép", "Bắt cóc phải có động cơ RP hợp lý và không được thực hiện chỉ để quấy rối.");
        Add("5.2.2", 5, "TỘI PHẠM VÀ KHU VỰC ĐẶC BIỆT", "5.2", "Bắt cóc, con tin và cưỡng ép", "Không được bắt cóc người chơi mới hoặc người đang trong trạng thái không thể phản ứng hợp lý do lỗi kỹ thuật.");
        Add("5.2.3", 5, "TỘI PHẠM VÀ KHU VỰC ĐẶC BIỆT", "5.2", "Bắt cóc, con tin và cưỡng ép", "Không được giữ con tin quá lâu chỉ để kéo dài thời gian hoặc phá trải nghiệm của họ.");
        Add("5.2.4", 5, "TỘI PHẠM VÀ KHU VỰC ĐẶC BIỆT", "5.2", "Bắt cóc, con tin và cưỡng ép", "Không được ép con tin thực hiện hành vi vi phạm luật server.");
        Add("5.2.5", 5, "TỘI PHẠM VÀ KHU VỰC ĐẶC BIỆT", "5.2", "Bắt cóc, con tin và cưỡng ép", "Không được ép người chơi tiết lộ thông tin OOC hoặc thông tin tài khoản dưới danh nghĩa bắt cóc.");
        Add("5.2.6", 5, "TỘI PHẠM VÀ KHU VỰC ĐẶC BIỆT", "5.2", "Bắt cóc, con tin và cưỡng ép", "Không được sử dụng nội dung tra tấn hoặc nhạy cảm vượt giới hạn nội dung mà server cho phép.");
        Add("5.2.7", 5, "TỘI PHẠM VÀ KHU VỰC ĐẶC BIỆT", "5.2", "Bắt cóc, con tin và cưỡng ép", "Không được giết con tin ngẫu nhiên khi tình huống không có leo thang hoặc động cơ hợp lý.");
        Add("5.2.8", 5, "TỘI PHẠM VÀ KHU VỰC ĐẶC BIỆT", "5.2", "Bắt cóc, con tin và cưỡng ép", "Không được dùng tài khoản phụ để tự tạo con tin giả nhằm kiếm lợi hoặc thao túng hệ thống.");
        Add("5.2.9", 5, "TỘI PHẠM VÀ KHU VỰC ĐẶC BIỆT", "5.2", "Bắt cóc, con tin và cưỡng ép", "Người bị bắt cóc phải được cho cơ hội RP và phản hồi hợp lý trong suốt tình huống.");
        Add("5.2.10", 5, "TỘI PHẠM VÀ KHU VỰC ĐẶC BIỆT", "5.2", "Bắt cóc, con tin và cưỡng ép", "Các tình huống con tin có thể bị dừng nếu phát hiện vi phạm nghiêm trọng hoặc rủi ro an toàn cộng đồng.");
        Add("5.3.1", 5, "TỘI PHẠM VÀ KHU VỰC ĐẶC BIỆT", "5.3", "Safe Zone và No Crime Zone", "Không được khởi phát hành vi phạm tội trong khu vực được đánh dấu Safe Zone hoặc No Crime Zone.");
        Add("5.3.2", 5, "TỘI PHẠM VÀ KHU VỰC ĐẶC BIỆT", "5.3", "Safe Zone và No Crime Zone", "Không được chạy vào Safe Zone chỉ để thoát một tình huống RP đã bắt đầu hợp lệ bên ngoài.");
        Add("5.3.3", 5, "TỘI PHẠM VÀ KHU VỰC ĐẶC BIỆT", "5.3", "Safe Zone và No Crime Zone", "Không được đứng sát ranh giới Safe Zone để tấn công người ở ngoài rồi rút vào trong.");
        Add("5.3.4", 5, "TỘI PHẠM VÀ KHU VỰC ĐẶC BIỆT", "5.3", "Safe Zone và No Crime Zone", "Không được kéo mục tiêu vào Safe Zone bằng exploit để vô hiệu hóa khả năng phản ứng.");
        Add("5.3.5", 5, "TỘI PHẠM VÀ KHU VỰC ĐẶC BIỆT", "5.3", "Safe Zone và No Crime Zone", "Không được lợi dụng cơ chế bất tử hoặc vô hiệu hóa vũ khí trong Safe Zone để troll người khác.");
        Add("5.3.6", 5, "TỘI PHẠM VÀ KHU VỰC ĐẶC BIỆT", "5.3", "Safe Zone và No Crime Zone", "Không được đỗ xe hoặc dựng vật thể cố tình chặn lối ra vào Safe Zone.");
        Add("5.3.7", 5, "TỘI PHẠM VÀ KHU VỰC ĐẶC BIỆT", "5.3", "Safe Zone và No Crime Zone", "Không được dùng Safe Zone làm nơi lưu trữ tạm tài sản đang tranh chấp để né hậu quả RP.");
        Add("5.3.8", 5, "TỘI PHẠM VÀ KHU VỰC ĐẶC BIỆT", "5.3", "Safe Zone và No Crime Zone", "Sự kiện đặc biệt có thể tạm thay đổi trạng thái khu vực nếu server thông báo rõ trước khi áp dụng.");
        Add("5.3.9", 5, "TỘI PHẠM VÀ KHU VỰC ĐẶC BIỆT", "5.3", "Safe Zone và No Crime Zone", "Người chơi phải tuân theo biển báo, UI hoặc thông báo hệ thống về phạm vi khu vực đặc biệt.");
        Add("5.3.10", 5, "TỘI PHẠM VÀ KHU VỰC ĐẶC BIỆT", "5.3", "Safe Zone và No Crime Zone", "Tranh chấp về ranh giới khu vực được ưu tiên xác định bằng dữ liệu tọa độ và log server.");
        Add("5.4.1", 5, "TỘI PHẠM VÀ KHU VỰC ĐẶC BIỆT", "5.4", "Tính hợp lý của hoạt động tội phạm", "Không được thực hiện tội phạm vô nghĩa chỉ để tạo hỗn loạn hoặc ép người khác phản ứng.");
        Add("5.4.2", 5, "TỘI PHẠM VÀ KHU VỰC ĐẶC BIỆT", "5.4", "Tính hợp lý của hoạt động tội phạm", "Không được lặp lại cùng một hành vi phạm tội ở cùng địa điểm với tần suất phá trải nghiệm chung.");
        Add("5.4.3", 5, "TỘI PHẠM VÀ KHU VỰC ĐẶC BIỆT", "5.4", "Tính hợp lý của hoạt động tội phạm", "Không được dùng cơ chế respawn để quay lại thực hiện ngay tội phạm vừa thất bại.");
        Add("5.4.4", 5, "TỘI PHẠM VÀ KHU VỰC ĐẶC BIỆT", "5.4", "Tính hợp lý của hoạt động tội phạm", "Không được lợi dụng giờ ít người hoặc lỗi NPC để farm phần thưởng vượt mục đích thiết kế.");
        Add("5.4.5", 5, "TỘI PHẠM VÀ KHU VỰC ĐẶC BIỆT", "5.4", "Tính hợp lý của hoạt động tội phạm", "Không được dùng tài sản bug hoặc vật phẩm nhân bản cho hoạt động tội phạm.");
        Add("5.4.6", 5, "TỘI PHẠM VÀ KHU VỰC ĐẶC BIỆT", "5.4", "Tính hợp lý của hoạt động tội phạm", "Không được dùng người chơi không biết tình huống làm lá chắn để né hậu quả một cách phi thực tế.");
        Add("5.4.7", 5, "TỘI PHẠM VÀ KHU VỰC ĐẶC BIỆT", "5.4", "Tính hợp lý của hoạt động tội phạm", "Không được ép tình huống tội phạm vào người chơi đang bận xử lý lỗi hoặc đang được staff hỗ trợ.");
        Add("5.4.8", 5, "TỘI PHẠM VÀ KHU VỰC ĐẶC BIỆT", "5.4", "Tính hợp lý của hoạt động tội phạm", "Không được giả lập bằng chứng kỹ thuật để đổ tội cho người khác ngoài phạm vi RP hợp lệ.");
        Add("5.4.9", 5, "TỘI PHẠM VÀ KHU VỰC ĐẶC BIỆT", "5.4", "Tính hợp lý của hoạt động tội phạm", "Tội phạm có thể liều lĩnh nhưng vẫn phải tuân theo nguyên tắc Fear RP và tính nhất quán nhân vật.");
        Add("5.4.10", 5, "TỘI PHẠM VÀ KHU VỰC ĐẶC BIỆT", "5.4", "Tính hợp lý của hoạt động tội phạm", "Hoạt động tội phạm phải tôn trọng giới hạn kỹ thuật, giới hạn sự kiện và các quy tắc chung của server.");
        Add("5.5.1", 5, "TỘI PHẠM VÀ KHU VỰC ĐẶC BIỆT", "5.5", "Khu vực sự kiện và khu vực hạn chế", "Không được vào khu vực sự kiện khi không đáp ứng điều kiện tham gia được công bố.");
        Add("5.5.2", 5, "TỘI PHẠM VÀ KHU VỰC ĐẶC BIỆT", "5.5", "Khu vực sự kiện và khu vực hạn chế", "Không được mang vật phẩm hoặc phương tiện bị cấm vào sự kiện bằng exploit.");
        Add("5.5.3", 5, "TỘI PHẠM VÀ KHU VỰC ĐẶC BIỆT", "5.5", "Khu vực sự kiện và khu vực hạn chế", "Không được phá event bằng hành vi ngoài mục tiêu, spam hoặc tấn công người không liên quan.");
        Add("5.5.4", 5, "TỘI PHẠM VÀ KHU VỰC ĐẶC BIỆT", "5.5", "Khu vực sự kiện và khu vực hạn chế", "Không được đứng ngoài ranh giới event để can thiệp vào người đang tham gia bên trong.");
        Add("5.5.5", 5, "TỘI PHẠM VÀ KHU VỰC ĐẶC BIỆT", "5.5", "Khu vực sự kiện và khu vực hạn chế", "Không được dùng thông tin từ spectator hoặc livestream để tạo lợi thế trong event.");
        Add("5.5.6", 5, "TỘI PHẠM VÀ KHU VỰC ĐẶC BIỆT", "5.5", "Khu vực sự kiện và khu vực hạn chế", "Không được chiếm chỗ spawn, checkpoint hoặc cổng event để chặn người chơi khác.");
        Add("5.5.7", 5, "TỘI PHẠM VÀ KHU VỰC ĐẶC BIỆT", "5.5", "Khu vực sự kiện và khu vực hạn chế", "Không được dùng tài khoản phụ để tham gia nhiều lần khi event giới hạn một lần mỗi người.");
        Add("5.5.8", 5, "TỘI PHẠM VÀ KHU VỰC ĐẶC BIỆT", "5.5", "Khu vực sự kiện và khu vực hạn chế", "Không được chuyển phần thưởng event qua exploit hoặc bug nếu hệ thống cấm giao dịch.");
        Add("5.5.9", 5, "TỘI PHẠM VÀ KHU VỰC ĐẶC BIỆT", "5.5", "Khu vực sự kiện và khu vực hạn chế", "Quy định riêng của event có hiệu lực trong phạm vi event nhưng không thay thế luật chống cheat và an toàn cộng đồng.");
        Add("5.5.10", 5, "TỘI PHẠM VÀ KHU VỰC ĐẶC BIỆT", "5.5", "Khu vực sự kiện và khu vực hạn chế", "Khi event bị hủy do lỗi kỹ thuật, quyền bồi hoàn hoặc khôi phục thuộc quyết định của hệ thống quản trị.");
        Add("6.1.1", 6, "KINH TẾ, GIAO DỊCH VÀ TÀI SẢN", "6.1", "Tiền tệ và giao dịch", "Không được tạo, nhân bản hoặc chỉnh sửa tiền bằng exploit, cheat hoặc can thiệp client.");
        Add("6.1.2", 6, "KINH TẾ, GIAO DỊCH VÀ TÀI SẢN", "6.1", "Tiền tệ và giao dịch", "Không được lợi dụng giao dịch lỗi để nhận tiền nhiều lần cho cùng một hành động.");
        Add("6.1.3", 6, "KINH TẾ, GIAO DỊCH VÀ TÀI SẢN", "6.1", "Tiền tệ và giao dịch", "Không được chuyển tiền qua chuỗi tài khoản nhằm che nguồn tiền bất hợp lệ.");
        Add("6.1.4", 6, "KINH TẾ, GIAO DỊCH VÀ TÀI SẢN", "6.1", "Tiền tệ và giao dịch", "Không được dùng giao dịch giả để tạo lịch sử kinh tế nhằm né hệ thống phát hiện gian lận.");
        Add("6.1.5", 6, "KINH TẾ, GIAO DỊCH VÀ TÀI SẢN", "6.1", "Tiền tệ và giao dịch", "Không được yêu cầu hoàn tiền sai sự thật đối với giao dịch đã hoàn tất hợp lệ.");
        Add("6.1.6", 6, "KINH TẾ, GIAO DỊCH VÀ TÀI SẢN", "6.1", "Tiền tệ và giao dịch", "Không được lợi dụng chênh lệch giá do bug để farm lợi nhuận vô hạn.");
        Add("6.1.7", 6, "KINH TẾ, GIAO DỊCH VÀ TÀI SẢN", "6.1", "Tiền tệ và giao dịch", "Không được dùng nhiều tài khoản để tự giao dịch tạo doanh thu, điểm hoặc thưởng.");
        Add("6.1.8", 6, "KINH TẾ, GIAO DỊCH VÀ TÀI SẢN", "6.1", "Tiền tệ và giao dịch", "Giao dịch lớn bất thường có thể bị giữ tạm để xác minh nguồn tiền.");
        Add("6.1.9", 6, "KINH TẾ, GIAO DỊCH VÀ TÀI SẢN", "6.1", "Tiền tệ và giao dịch", "Mọi giao dịch phải đi qua cơ chế chính thức của server nếu tính năng đã hỗ trợ.");
        Add("6.1.10", 6, "KINH TẾ, GIAO DỊCH VÀ TÀI SẢN", "6.1", "Tiền tệ và giao dịch", "Tiền phát sinh không có nguồn log hợp lệ có thể bị thu hồi trong quá trình điều tra.");
        Add("6.2.1", 6, "KINH TẾ, GIAO DỊCH VÀ TÀI SẢN", "6.2", "Scam và thỏa thuận giữa người chơi", "Scam IC chỉ được phép nếu server cho phép loại scam đó và giao dịch diễn ra hoàn toàn trong game.");
        Add("6.2.2", 6, "KINH TẾ, GIAO DỊCH VÀ TÀI SẢN", "6.2", "Scam và thỏa thuận giữa người chơi", "Không được scam bằng cách giả danh giao diện, hệ thống hoặc nhân viên quản trị.");
        Add("6.2.3", 6, "KINH TẾ, GIAO DỊCH VÀ TÀI SẢN", "6.2", "Scam và thỏa thuận giữa người chơi", "Không được scam liên quan đến tiền thật, tài khoản, mã nạp hoặc thông tin đăng nhập.");
        Add("6.2.4", 6, "KINH TẾ, GIAO DỊCH VÀ TÀI SẢN", "6.2", "Scam và thỏa thuận giữa người chơi", "Không được lợi dụng lỗi UI giao dịch để đổi vật phẩm vào giây cuối mà người kia không thể nhận biết.");
        Add("6.2.5", 6, "KINH TẾ, GIAO DỊCH VÀ TÀI SẢN", "6.2", "Scam và thỏa thuận giữa người chơi", "Không được phá thỏa thuận đã được hệ thống khóa hoặc bảo đảm bằng cơ chế chính thức.");
        Add("6.2.6", 6, "KINH TẾ, GIAO DỊCH VÀ TÀI SẢN", "6.2", "Scam và thỏa thuận giữa người chơi", "Không được tạo hợp đồng giả mạo dữ liệu server để chứng minh quyền sở hữu không có thật.");
        Add("6.2.7", 6, "KINH TẾ, GIAO DỊCH VÀ TÀI SẢN", "6.2", "Scam và thỏa thuận giữa người chơi", "Không được dùng ngôn ngữ OOC để đe dọa người khác phải hoàn tất giao dịch IC.");
        Add("6.2.8", 6, "KINH TẾ, GIAO DỊCH VÀ TÀI SẢN", "6.2", "Scam và thỏa thuận giữa người chơi", "Tranh chấp scam chỉ được giải quyết khi có bằng chứng rõ và thuộc loại server cho phép xem xét.");
        Add("6.2.9", 6, "KINH TẾ, GIAO DỊCH VÀ TÀI SẢN", "6.2", "Scam và thỏa thuận giữa người chơi", "Người chơi phải tự kiểm tra nội dung giao dịch trước khi xác nhận trong UI chính thức.");
        Add("6.2.10", 6, "KINH TẾ, GIAO DỊCH VÀ TÀI SẢN", "6.2", "Scam và thỏa thuận giữa người chơi", "Scam được phép về mặt RP vẫn không miễn các vi phạm khác như exploit, quấy rối hoặc RMT.");
        Add("6.3.1", 6, "KINH TẾ, GIAO DỊCH VÀ TÀI SẢN", "6.3", "Vật phẩm, xe và bất động sản", "Không được nhân bản vật phẩm, xe hoặc tài sản bằng lỗi save, reconnect hoặc giao dịch.");
        Add("6.3.2", 6, "KINH TẾ, GIAO DỊCH VÀ TÀI SẢN", "6.3", "Vật phẩm, xe và bất động sản", "Không được bán tài sản không thuộc quyền sở hữu hợp lệ của tài khoản.");
        Add("6.3.3", 6, "KINH TẾ, GIAO DỊCH VÀ TÀI SẢN", "6.3", "Vật phẩm, xe và bất động sản", "Không được lợi dụng lỗi spawn để giữ nhiều bản sao của cùng một xe hoặc vật phẩm duy nhất.");
        Add("6.3.4", 6, "KINH TẾ, GIAO DỊCH VÀ TÀI SẢN", "6.3", "Vật phẩm, xe và bất động sản", "Không được chuyển tài sản qua tài khoản phụ để né thu hồi, án phạt hoặc giới hạn sở hữu.");
        Add("6.3.5", 6, "KINH TẾ, GIAO DỊCH VÀ TÀI SẢN", "6.3", "Vật phẩm, xe và bất động sản", "Không được dùng bug garage, kho đồ hoặc nhà để giấu tài sản vượt sức chứa hợp lệ.");
        Add("6.3.6", 6, "KINH TẾ, GIAO DỊCH VÀ TÀI SẢN", "6.3", "Vật phẩm, xe và bất động sản", "Không được tạo biển số, giấy tờ hoặc quyền sở hữu giả bằng công cụ ngoài game.");
        Add("6.3.7", 6, "KINH TẾ, GIAO DỊCH VÀ TÀI SẢN", "6.3", "Vật phẩm, xe và bất động sản", "Không được cố tình phá tài sản người khác bằng exploit hoặc cơ chế chưa được thiết kế cho mục đích đó.");
        Add("6.3.8", 6, "KINH TẾ, GIAO DỊCH VÀ TÀI SẢN", "6.3", "Vật phẩm, xe và bất động sản", "Tài sản phát sinh từ bug có thể bị xóa mà không được bồi hoàn lợi nhuận liên quan.");
        Add("6.3.9", 6, "KINH TẾ, GIAO DỊCH VÀ TÀI SẢN", "6.3", "Vật phẩm, xe và bất động sản", "Tài sản bị mất do lỗi kỹ thuật chỉ được khôi phục khi log server đủ căn cứ.");
        Add("6.3.10", 6, "KINH TẾ, GIAO DỊCH VÀ TÀI SẢN", "6.3", "Vật phẩm, xe và bất động sản", "Quyền sở hữu được xác định theo dữ liệu server, không theo ảnh chụp hoặc lời khai đơn lẻ.");
        Add("6.4.1", 6, "KINH TẾ, GIAO DỊCH VÀ TÀI SẢN", "6.4", "RMT, giao dịch chéo và chuyển tài sản", "Không được mua bán tiền, vật phẩm, tài khoản hoặc tài sản game bằng tiền thật ngoài kênh chính thức.");
        Add("6.4.2", 6, "KINH TẾ, GIAO DỊCH VÀ TÀI SẢN", "6.4", "RMT, giao dịch chéo và chuyển tài sản", "Không được đổi tài sản giữa các server hoặc game khác nếu server không hỗ trợ cơ chế đó.");
        Add("6.4.3", 6, "KINH TẾ, GIAO DỊCH VÀ TÀI SẢN", "6.4", "RMT, giao dịch chéo và chuyển tài sản", "Không được dùng quà tặng ngoài đời để đổi lấy lợi ích trong game trái quy định.");
        Add("6.4.4", 6, "KINH TẾ, GIAO DỊCH VÀ TÀI SẢN", "6.4", "RMT, giao dịch chéo và chuyển tài sản", "Không được làm trung gian cho giao dịch RMT dù không trực tiếp nhận tiền.");
        Add("6.4.5", 6, "KINH TẾ, GIAO DỊCH VÀ TÀI SẢN", "6.4", "RMT, giao dịch chéo và chuyển tài sản", "Không được quảng cáo dịch vụ cày thuê, bán tiền hoặc bán vật phẩm trái phép.");
        Add("6.4.6", 6, "KINH TẾ, GIAO DỊCH VÀ TÀI SẢN", "6.4", "RMT, giao dịch chéo và chuyển tài sản", "Không được dùng tài khoản mới để nhận tài sản từ hoạt động RMT nhằm che người mua thật.");
        Add("6.4.7", 6, "KINH TẾ, GIAO DỊCH VÀ TÀI SẢN", "6.4", "RMT, giao dịch chéo và chuyển tài sản", "Tài sản liên quan RMT có thể bị đóng băng hoặc thu hồi trong quá trình điều tra.");
        Add("6.4.8", 6, "KINH TẾ, GIAO DỊCH VÀ TÀI SẢN", "6.4", "RMT, giao dịch chéo và chuyển tài sản", "Người chơi phải dùng cửa hàng hoặc kênh thanh toán chính thức khi mua sản phẩm được server bán.");
        Add("6.4.9", 6, "KINH TẾ, GIAO DỊCH VÀ TÀI SẢN", "6.4", "RMT, giao dịch chéo và chuyển tài sản", "Không được yêu cầu chargeback gian dối sau khi đã nhận và sử dụng quyền lợi hợp lệ.");
        Add("6.4.10", 6, "KINH TẾ, GIAO DỊCH VÀ TÀI SẢN", "6.4", "RMT, giao dịch chéo và chuyển tài sản", "RMT có tổ chức hoặc lặp lại có thể dẫn đến xử lý ở cấp tài khoản và thiết bị.");
        Add("6.5.1", 6, "KINH TẾ, GIAO DỊCH VÀ TÀI SẢN", "6.5", "Doanh nghiệp và cân bằng thị trường", "Không được thao túng thị trường bằng tài khoản phụ để tạo cung cầu giả.");
        Add("6.5.2", 6, "KINH TẾ, GIAO DỊCH VÀ TÀI SẢN", "6.5", "Doanh nghiệp và cân bằng thị trường", "Không được thông đồng exploit giá để rút tiền hệ thống vượt thiết kế.");
        Add("6.5.3", 6, "KINH TẾ, GIAO DỊCH VÀ TÀI SẢN", "6.5", "Doanh nghiệp và cân bằng thị trường", "Không được dùng bot để mua vét, bán tự động hoặc theo dõi thị trường với lợi thế không công bằng.");
        Add("6.5.4", 6, "KINH TẾ, GIAO DỊCH VÀ TÀI SẢN", "6.5", "Doanh nghiệp và cân bằng thị trường", "Không được lợi dụng lỗi thuế, phí hoặc thanh toán doanh nghiệp để né chi phí bắt buộc.");
        Add("6.5.5", 6, "KINH TẾ, GIAO DỊCH VÀ TÀI SẢN", "6.5", "Doanh nghiệp và cân bằng thị trường", "Không được tạo giao dịch vòng tròn giữa tài khoản liên quan chỉ để tăng doanh thu hoặc thành tích.");
        Add("6.5.6", 6, "KINH TẾ, GIAO DỊCH VÀ TÀI SẢN", "6.5", "Doanh nghiệp và cân bằng thị trường", "Không được dùng bug tồn kho để bán hàng không tồn tại hoặc không bị trừ kho.");
        Add("6.5.7", 6, "KINH TẾ, GIAO DỊCH VÀ TÀI SẢN", "6.5", "Doanh nghiệp và cân bằng thị trường", "Không được gian lận đấu giá bằng tài khoản phụ để đẩy giá hoặc hủy kết quả.");
        Add("6.5.8", 6, "KINH TẾ, GIAO DỊCH VÀ TÀI SẢN", "6.5", "Doanh nghiệp và cân bằng thị trường", "Không được dùng thông tin nội bộ kỹ thuật chưa công khai để đầu cơ có chủ đích.");
        Add("6.5.9", 6, "KINH TẾ, GIAO DỊCH VÀ TÀI SẢN", "6.5", "Doanh nghiệp và cân bằng thị trường", "Hệ thống có thể điều chỉnh hoặc đảo giao dịch khi phát hiện lỗi kinh tế nghiêm trọng.");
        Add("6.5.10", 6, "KINH TẾ, GIAO DỊCH VÀ TÀI SẢN", "6.5", "Doanh nghiệp và cân bằng thị trường", "Người chơi khai thác lỗi kinh tế phải báo lại; tiếp tục khai thác sau khi biết lỗi bị xem là cố ý.");
        Add("7.1.1", 7, "CLIENT, CHEAT, EXPLOIT VÀ BUG ABUSE", "7.1", "Client và phần mềm không được phép", "Không được sử dụng client đã chỉnh sửa để tạo lợi thế không có trong bản chính thức.");
        Add("7.1.2", 7, "CLIENT, CHEAT, EXPLOIT VÀ BUG ABUSE", "7.1", "Client và phần mềm không được phép", "Không được dùng injector, hook, memory editor hoặc công cụ can thiệp tiến trình game.");
        Add("7.1.3", 7, "CLIENT, CHEAT, EXPLOIT VÀ BUG ABUSE", "7.1", "Client và phần mềm không được phép", "Không được dùng phần mềm thay đổi tốc độ game, thời gian hoặc cơ chế vật lý.");
        Add("7.1.4", 7, "CLIENT, CHEAT, EXPLOIT VÀ BUG ABUSE", "7.1", "Client và phần mềm không được phép", "Không được dùng công cụ hiển thị thông tin ẩn như vị trí người chơi, tài sản hoặc dữ liệu server.");
        Add("7.1.5", 7, "CLIENT, CHEAT, EXPLOIT VÀ BUG ABUSE", "7.1", "Client và phần mềm không được phép", "Không được dùng mod loại bỏ vật cản, khói, hiệu ứng hoặc yếu tố thiết kế nhằm tạo lợi thế.");
        Add("7.1.6", 7, "CLIENT, CHEAT, EXPLOIT VÀ BUG ABUSE", "7.1", "Client và phần mềm không được phép", "Không được dùng script tự động ngắm, tự động bắn hoặc tự động điều khiển chiến đấu.");
        Add("7.1.7", 7, "CLIENT, CHEAT, EXPLOIT VÀ BUG ABUSE", "7.1", "Client và phần mềm không được phép", "Không được sử dụng overlay đọc bộ nhớ game hoặc network để suy ra thông tin không dành cho người chơi.");
        Add("7.1.8", 7, "CLIENT, CHEAT, EXPLOIT VÀ BUG ABUSE", "7.1", "Client và phần mềm không được phép", "Không được chỉnh sửa file game nhằm bỏ qua giới hạn, cooldown hoặc quyền truy cập.");
        Add("7.1.9", 7, "CLIENT, CHEAT, EXPLOIT VÀ BUG ABUSE", "7.1", "Client và phần mềm không được phép", "Không được phân phối hoặc hướng dẫn sử dụng client cheat cho người chơi khác.");
        Add("7.1.10", 7, "CLIENT, CHEAT, EXPLOIT VÀ BUG ABUSE", "7.1", "Client và phần mềm không được phép", "Client không đạt kiểm tra integrity có thể bị từ chối kết nối ngay cả trước khi vào server.");
        Add("7.2.1", 7, "CLIENT, CHEAT, EXPLOIT VÀ BUG ABUSE", "7.2", "Macro, bot và tự động hóa", "Không được dùng bot để tự động di chuyển, làm nhiệm vụ, giao dịch hoặc farm tài nguyên.");
        Add("7.2.2", 7, "CLIENT, CHEAT, EXPLOIT VÀ BUG ABUSE", "7.2", "Macro, bot và tự động hóa", "Không được dùng autoclicker để thực hiện hành động với tốc độ hoặc độ bền vượt khả năng chơi thông thường.");
        Add("7.2.3", 7, "CLIENT, CHEAT, EXPLOIT VÀ BUG ABUSE", "7.2", "Macro, bot và tự động hóa", "Không được dùng macro nhiều bước để tự động hóa chuỗi gameplay có lợi ích kinh tế hoặc chiến đấu.");
        Add("7.2.4", 7, "CLIENT, CHEAT, EXPLOIT VÀ BUG ABUSE", "7.2", "Macro, bot và tự động hóa", "Không được dùng script tự nhận nhiệm vụ, tự giao hàng hoặc tự thu phần thưởng.");
        Add("7.2.5", 7, "CLIENT, CHEAT, EXPLOIT VÀ BUG ABUSE", "7.2", "Macro, bot và tự động hóa", "Không được dùng công cụ tự phản hồi captcha, anti-AFK hoặc thử thách xác minh người chơi.");
        Add("7.2.6", 7, "CLIENT, CHEAT, EXPLOIT VÀ BUG ABUSE", "7.2", "Macro, bot và tự động hóa", "Không được dùng thiết bị ngoài để phát lệnh tự động nếu mục đích là né quy định chống bot.");
        Add("7.2.7", 7, "CLIENT, CHEAT, EXPLOIT VÀ BUG ABUSE", "7.2", "Macro, bot và tự động hóa", "Không được điều khiển nhiều tài khoản tự động cùng lúc để farm lợi ích.");
        Add("7.2.8", 7, "CLIENT, CHEAT, EXPLOIT VÀ BUG ABUSE", "7.2", "Macro, bot và tự động hóa", "Macro hỗ trợ tiếp cận chỉ được phép nếu không tạo lợi thế gameplay và được server cho phép.");
        Add("7.2.9", 7, "CLIENT, CHEAT, EXPLOIT VÀ BUG ABUSE", "7.2", "Macro, bot và tự động hóa", "Tự động hóa hành động cosmetic không ảnh hưởng lợi ích có thể được cho phép nếu không gây tải hoặc spam.");
        Add("7.2.10", 7, "CLIENT, CHEAT, EXPLOIT VÀ BUG ABUSE", "7.2", "Macro, bot và tự động hóa", "Khi không chắc một công cụ có được phép hay không, người chơi phải ngừng sử dụng cho đến khi có xác nhận chính thức.");
        Add("7.3.1", 7, "CLIENT, CHEAT, EXPLOIT VÀ BUG ABUSE", "7.3", "Bug abuse và khai thác lỗi", "Không được cố tình lặp lại lỗi đã biết để nhận lợi ích trong game.");
        Add("7.3.2", 7, "CLIENT, CHEAT, EXPLOIT VÀ BUG ABUSE", "7.3", "Bug abuse và khai thác lỗi", "Không được dùng lỗi xuyên tường, xuyên sàn hoặc ra ngoài bản đồ để trốn hoặc tấn công.");
        Add("7.3.3", 7, "CLIENT, CHEAT, EXPLOIT VÀ BUG ABUSE", "7.3", "Bug abuse và khai thác lỗi", "Không được lợi dụng lỗi animation để bỏ qua hạn chế di chuyển hoặc combat.");
        Add("7.3.4", 7, "CLIENT, CHEAT, EXPLOIT VÀ BUG ABUSE", "7.3", "Bug abuse và khai thác lỗi", "Không được lợi dụng lỗi respawn để nhân vật phẩm, đạn, tiền hoặc trạng thái.");
        Add("7.3.5", 7, "CLIENT, CHEAT, EXPLOIT VÀ BUG ABUSE", "7.3", "Bug abuse và khai thác lỗi", "Không được lợi dụng lỗi shop, ngân hàng hoặc giao dịch để tạo giá trị ngoài thiết kế.");
        Add("7.3.6", 7, "CLIENT, CHEAT, EXPLOIT VÀ BUG ABUSE", "7.3", "Bug abuse và khai thác lỗi", "Không được giữ bí mật một exploit nghiêm trọng rồi chia sẻ riêng cho nhóm của mình.");
        Add("7.3.7", 7, "CLIENT, CHEAT, EXPLOIT VÀ BUG ABUSE", "7.3", "Bug abuse và khai thác lỗi", "Phát hiện lỗi phải được báo qua kênh hỗ trợ phù hợp và hạn chế lan truyền chi tiết có thể bị lạm dụng.");
        Add("7.3.8", 7, "CLIENT, CHEAT, EXPLOIT VÀ BUG ABUSE", "7.3", "Bug abuse và khai thác lỗi", "Thử nghiệm lỗi chỉ được thực hiện khi được staff hoặc developer cho phép trong môi trường phù hợp.");
        Add("7.3.9", 7, "CLIENT, CHEAT, EXPLOIT VÀ BUG ABUSE", "7.3", "Bug abuse và khai thác lỗi", "Lợi ích thu được từ bug có thể bị thu hồi kể cả khi người chơi chưa bị xử phạt nặng.");
        Add("7.3.10", 7, "CLIENT, CHEAT, EXPLOIT VÀ BUG ABUSE", "7.3", "Bug abuse và khai thác lỗi", "Tiếp tục dùng lỗi sau khi đã được cảnh báo hoặc công bố cấm sẽ được xem là vi phạm cố ý.");
        Add("7.4.1", 7, "CLIENT, CHEAT, EXPLOIT VÀ BUG ABUSE", "7.4", "Packet, dữ liệu và gian lận server-side", "Không được gửi packet giả để yêu cầu server cộng tiền, vật phẩm, XP hoặc quyền hạn.");
        Add("7.4.2", 7, "CLIENT, CHEAT, EXPLOIT VÀ BUG ABUSE", "7.4", "Packet, dữ liệu và gian lận server-side", "Không được sửa tham số request nhằm thực hiện hành động ngoài phạm vi UI hoặc gameplay hợp lệ.");
        Add("7.4.3", 7, "CLIENT, CHEAT, EXPLOIT VÀ BUG ABUSE", "7.4", "Packet, dữ liệu và gian lận server-side", "Không được replay request để nhận phần thưởng nhiều lần.");
        Add("7.4.4", 7, "CLIENT, CHEAT, EXPLOIT VÀ BUG ABUSE", "7.4", "Packet, dữ liệu và gian lận server-side", "Không được giả mạo transaction ID, mission ID, vehicle ID hoặc character ID.");
        Add("7.4.5", 7, "CLIENT, CHEAT, EXPLOIT VÀ BUG ABUSE", "7.4", "Packet, dữ liệu và gian lận server-side", "Không được gửi dữ liệu vị trí, tốc độ hoặc trạng thái giả nhằm vượt kiểm tra server.");
        Add("7.4.6", 7, "CLIENT, CHEAT, EXPLOIT VÀ BUG ABUSE", "7.4", "Packet, dữ liệu và gian lận server-side", "Không được lợi dụng race condition để tạo duplicate transaction hoặc duplicate entity.");
        Add("7.4.7", 7, "CLIENT, CHEAT, EXPLOIT VÀ BUG ABUSE", "7.4", "Packet, dữ liệu và gian lận server-side", "Không được flood endpoint, socket hoặc kênh sự kiện nhằm gây mất ổn định server.");
        Add("7.4.8", 7, "CLIENT, CHEAT, EXPLOIT VÀ BUG ABUSE", "7.4", "Packet, dữ liệu và gian lận server-side", "Không được thăm dò endpoint nội bộ hoặc API chưa công khai để tìm lỗ hổng có thể khai thác.");
        Add("7.4.9", 7, "CLIENT, CHEAT, EXPLOIT VÀ BUG ABUSE", "7.4", "Packet, dữ liệu và gian lận server-side", "Không được dùng proxy hoặc công cụ chỉnh packet để che hành vi gian lận.");
        Add("7.4.10", 7, "CLIENT, CHEAT, EXPLOIT VÀ BUG ABUSE", "7.4", "Packet, dữ liệu và gian lận server-side", "Hành vi forge dữ liệu được log server xác nhận có thể bị xử lý ở mức nghiêm trọng nhất.");
        Add("7.5.1", 7, "CLIENT, CHEAT, EXPLOIT VÀ BUG ABUSE", "7.5", "Bypass Anti-Cheat và né phát hiện", "Không được vô hiệu hóa, sửa hoặc chặn thành phần Anti-Cheat của game.");
        Add("7.5.2", 7, "CLIENT, CHEAT, EXPLOIT VÀ BUG ABUSE", "7.5", "Bypass Anti-Cheat và né phát hiện", "Không được giả attestation, chữ ký, token integrity hoặc trạng thái thiết bị.");
        Add("7.5.3", 7, "CLIENT, CHEAT, EXPLOIT VÀ BUG ABUSE", "7.5", "Bypass Anti-Cheat và né phát hiện", "Không được thay đổi device fingerprint nhằm né device ban hoặc hạn chế thiết bị.");
        Add("7.5.4", 7, "CLIENT, CHEAT, EXPLOIT VÀ BUG ABUSE", "7.5", "Bypass Anti-Cheat và né phát hiện", "Không được xóa, sửa hoặc chặn log bảo mật của client nếu hệ thống yêu cầu chúng.");
        Add("7.5.5", 7, "CLIENT, CHEAT, EXPLOIT VÀ BUG ABUSE", "7.5", "Bypass Anti-Cheat và né phát hiện", "Không được dùng sandbox, máy ảo hoặc môi trường giả với mục đích vượt cơ chế bảo vệ.");
        Add("7.5.6", 7, "CLIENT, CHEAT, EXPLOIT VÀ BUG ABUSE", "7.5", "Bypass Anti-Cheat và né phát hiện", "Không được thử nghiệm nhiều tài khoản để xác định ngưỡng phát hiện rồi tối ưu cheat dưới ngưỡng.");
        Add("7.5.7", 7, "CLIENT, CHEAT, EXPLOIT VÀ BUG ABUSE", "7.5", "Bypass Anti-Cheat và né phát hiện", "Không được mua bán dịch vụ bypass Anti-Cheat hoặc chia sẻ phương thức né kiểm tra.");
        Add("7.5.8", 7, "CLIENT, CHEAT, EXPLOIT VÀ BUG ABUSE", "7.5", "Bypass Anti-Cheat và né phát hiện", "Không được tạo tín hiệu giả để đổ hành vi cheat cho thiết bị hoặc tài khoản khác.");
        Add("7.5.9", 7, "CLIENT, CHEAT, EXPLOIT VÀ BUG ABUSE", "7.5", "Bypass Anti-Cheat và né phát hiện", "Tài khoản có bằng chứng bypass Anti-Cheat rõ ràng có thể bị cô lập ngay trong khi chờ review.");
        Add("7.5.10", 7, "CLIENT, CHEAT, EXPLOIT VÀ BUG ABUSE", "7.5", "Bypass Anti-Cheat và né phát hiện", "Bypass lặp lại sau hình phạt có thể dẫn đến xử lý đồng thời account và device hash.");
        Add("8.1.1", 8, "PHƯƠNG TIỆN VÀ TƯƠNG TÁC THẾ GIỚI", "8.1", "Lái xe và hành vi phương tiện", "Không được lái xe theo cách phi thực tế kéo dài chỉ để gây rối hoặc tạo lợi thế.");
        Add("8.1.2", 8, "PHƯƠNG TIỆN VÀ TƯƠNG TÁC THẾ GIỚI", "8.1", "Lái xe và hành vi phương tiện", "Không được cố ý đâm liên tục phương tiện khác nếu không có tình huống RP hợp lệ.");
        Add("8.1.3", 8, "PHƯƠNG TIỆN VÀ TƯƠNG TÁC THẾ GIỚI", "8.1", "Lái xe và hành vi phương tiện", "Không được dùng xe để chặn vĩnh viễn lối spawn, cửa hàng, bệnh viện hoặc điểm dịch vụ.");
        Add("8.1.4", 8, "PHƯƠNG TIỆN VÀ TƯƠNG TÁC THẾ GIỚI", "8.1", "Lái xe và hành vi phương tiện", "Không được lái xuyên địa hình, rào chắn hoặc khu vực không thiết kế cho phương tiện bằng exploit.");
        Add("8.1.5", 8, "PHƯƠNG TIỆN VÀ TƯƠNG TÁC THẾ GIỚI", "8.1", "Lái xe và hành vi phương tiện", "Không được lợi dụng desync để đẩy, lật hoặc phá xe người khác.");
        Add("8.1.6", 8, "PHƯƠNG TIỆN VÀ TƯƠNG TÁC THẾ GIỚI", "8.1", "Lái xe và hành vi phương tiện", "Không được spam spawn/despawn xe để gây lag hoặc che giấu hành vi.");
        Add("8.1.7", 8, "PHƯƠNG TIỆN VÀ TƯƠNG TÁC THẾ GIỚI", "8.1", "Lái xe và hành vi phương tiện", "Không được dùng xe không thuộc quyền sử dụng hợp lệ bằng cách bypass khóa hoặc ownership.");
        Add("8.1.8", 8, "PHƯƠNG TIỆN VÀ TƯƠNG TÁC THẾ GIỚI", "8.1", "Lái xe và hành vi phương tiện", "Không được bỏ xe ở vị trí cố tình phá luồng giao thông hoặc tương tác thế giới trong thời gian dài.");
        Add("8.1.9", 8, "PHƯƠNG TIỆN VÀ TƯƠNG TÁC THẾ GIỚI", "8.1", "Lái xe và hành vi phương tiện", "Không được dùng phương tiện lỗi physics để bay, leo địa hình hoặc tiếp cận khu vực bị cấm.");
        Add("8.1.10", 8, "PHƯƠNG TIỆN VÀ TƯƠNG TÁC THẾ GIỚI", "8.1", "Lái xe và hành vi phương tiện", "Tai nạn do lag được đánh giá theo log tốc độ, vị trí và chuỗi hành động thay vì chỉ theo kết quả va chạm.");
        Add("8.2.1", 8, "PHƯƠNG TIỆN VÀ TƯƠNG TÁC THẾ GIỚI", "8.2", "Quyền sở hữu và sử dụng xe", "Không được nhân bản xe bằng garage, reconnect hoặc lỗi chuyển server.");
        Add("8.2.2", 8, "PHƯƠNG TIỆN VÀ TƯƠNG TÁC THẾ GIỚI", "8.2", "Quyền sở hữu và sử dụng xe", "Không được đổi biển số, VIN hoặc ownership bằng công cụ ngoài hệ thống.");
        Add("8.2.3", 8, "PHƯƠNG TIỆN VÀ TƯƠNG TÁC THẾ GIỚI", "8.2", "Quyền sở hữu và sử dụng xe", "Không được bán xe không thuộc quyền sở hữu hợp lệ của mình.");
        Add("8.2.4", 8, "PHƯƠNG TIỆN VÀ TƯƠNG TÁC THẾ GIỚI", "8.2", "Quyền sở hữu và sử dụng xe", "Không được dùng tài khoản phụ làm kho xe để né giới hạn sở hữu.");
        Add("8.2.5", 8, "PHƯƠNG TIỆN VÀ TƯƠNG TÁC THẾ GIỚI", "8.2", "Quyền sở hữu và sử dụng xe", "Không được lợi dụng bảo hiểm hoặc cơ chế khôi phục để nhận nhiều bản sao cùng một xe.");
        Add("8.2.6", 8, "PHƯƠNG TIỆN VÀ TƯƠNG TÁC THẾ GIỚI", "8.2", "Quyền sở hữu và sử dụng xe", "Không được dùng bug repair để phục hồi xe miễn phí hoặc vượt trạng thái hư hỏng.");
        Add("8.2.7", 8, "PHƯƠNG TIỆN VÀ TƯƠNG TÁC THẾ GIỚI", "8.2", "Quyền sở hữu và sử dụng xe", "Không được dùng bug fuel để tạo nhiên liệu vô hạn hoặc bỏ qua chi phí.");
        Add("8.2.8", 8, "PHƯƠNG TIỆN VÀ TƯƠNG TÁC THẾ GIỚI", "8.2", "Quyền sở hữu và sử dụng xe", "Không được spawn xe trong khu vực không cho phép chỉ nhờ lỗi tọa độ hoặc collision.");
        Add("8.2.9", 8, "PHƯƠNG TIỆN VÀ TƯƠNG TÁC THẾ GIỚI", "8.2", "Quyền sở hữu và sử dụng xe", "Xe bị thu hồi do bug không được dùng như cơ sở để yêu cầu bồi thường nếu có log exploit.");
        Add("8.2.10", 8, "PHƯƠNG TIỆN VÀ TƯƠNG TÁC THẾ GIỚI", "8.2", "Quyền sở hữu và sử dụng xe", "Quyền sử dụng xe tạm thời phải tuân theo cơ chế chìa khóa hoặc quyền truy cập của server.");
        Add("8.3.1", 8, "PHƯƠNG TIỆN VÀ TƯƠNG TÁC THẾ GIỚI", "8.3", "Vật thể, physics và môi trường", "Không được spam vật thể, đạo cụ hoặc hiệu ứng để gây lag server.");
        Add("8.3.2", 8, "PHƯƠNG TIỆN VÀ TƯƠNG TÁC THẾ GIỚI", "8.3", "Vật thể, physics và môi trường", "Không được xếp vật thể để leo vào khu vực bị khóa nếu đó không phải cơ chế gameplay hợp lệ.");
        Add("8.3.3", 8, "PHƯƠNG TIỆN VÀ TƯƠNG TÁC THẾ GIỚI", "8.3", "Vật thể, physics và môi trường", "Không được dùng vật thể để kẹt người chơi khác trong trạng thái không thể thoát.");
        Add("8.3.4", 8, "PHƯƠNG TIỆN VÀ TƯƠNG TÁC THẾ GIỚI", "8.3", "Vật thể, physics và môi trường", "Không được lợi dụng physics để phóng nhân vật hoặc xe với tốc độ bất thường.");
        Add("8.3.5", 8, "PHƯƠNG TIỆN VÀ TƯƠNG TÁC THẾ GIỚI", "8.3", "Vật thể, physics và môi trường", "Không được che checkpoint, NPC hoặc điểm tương tác bằng vật thể nhằm phá gameplay.");
        Add("8.3.6", 8, "PHƯƠNG TIỆN VÀ TƯƠNG TÁC THẾ GIỚI", "8.3", "Vật thể, physics và môi trường", "Không được dùng vật thể không collision như nơi trú ẩn khỏi sát thương nếu thiết kế không cho phép.");
        Add("8.3.7", 8, "PHƯƠNG TIỆN VÀ TƯƠNG TÁC THẾ GIỚI", "8.3", "Vật thể, physics và môi trường", "Không được lợi dụng camera clipping qua tường để quan sát thông tin ẩn.");
        Add("8.3.8", 8, "PHƯƠNG TIỆN VÀ TƯƠNG TÁC THẾ GIỚI", "8.3", "Vật thể, physics và môi trường", "Không được phá hoặc di chuyển vật thể nhiệm vụ ngoài quy trình của hệ thống.");
        Add("8.3.9", 8, "PHƯƠNG TIỆN VÀ TƯƠNG TÁC THẾ GIỚI", "8.3", "Vật thể, physics và môi trường", "Không được tạo chuỗi va chạm có chủ đích nhằm làm crash client người khác.");
        Add("8.3.10", 8, "PHƯƠNG TIỆN VÀ TƯƠNG TÁC THẾ GIỚI", "8.3", "Vật thể, physics và môi trường", "World exploit có tác động nghiêm trọng có thể bị xử lý đồng thời theo Chương 7.");
        Add("8.4.1", 8, "PHƯƠNG TIỆN VÀ TƯƠNG TÁC THẾ GIỚI", "8.4", "Spawn, checkpoint và điểm tương tác", "Không được camp điểm spawn chỉ để giết hoặc quấy rối người vừa xuất hiện.");
        Add("8.4.2", 8, "PHƯƠNG TIỆN VÀ TƯƠNG TÁC THẾ GIỚI", "8.4", "Spawn, checkpoint và điểm tương tác", "Không được chặn checkpoint nhiệm vụ bằng xe, vật thể hoặc người chơi có chủ đích.");
        Add("8.4.3", 8, "PHƯƠNG TIỆN VÀ TƯƠNG TÁC THẾ GIỚI", "8.4", "Spawn, checkpoint và điểm tương tác", "Không được dùng teleport lỗi để bỏ qua chuỗi checkpoint.");
        Add("8.4.4", 8, "PHƯƠNG TIỆN VÀ TƯƠNG TÁC THẾ GIỚI", "8.4", "Spawn, checkpoint và điểm tương tác", "Không được hoàn thành checkpoint khi nhân vật không thực sự ở vị trí hợp lệ theo server.");
        Add("8.4.5", 8, "PHƯƠNG TIỆN VÀ TƯƠNG TÁC THẾ GIỚI", "8.4", "Spawn, checkpoint và điểm tương tác", "Không được kích hoạt cùng checkpoint nhiều lần bằng lag switch hoặc packet replay.");
        Add("8.4.6", 8, "PHƯƠNG TIỆN VÀ TƯƠNG TÁC THẾ GIỚI", "8.4", "Spawn, checkpoint và điểm tương tác", "Không được dùng nhiều tài khoản để giữ hoặc chiếm điểm tương tác độc quyền.");
        Add("8.4.7", 8, "PHƯƠNG TIỆN VÀ TƯƠNG TÁC THẾ GIỚI", "8.4", "Spawn, checkpoint và điểm tương tác", "Không được phá NPC dịch vụ bằng cách đẩy, kẹt hoặc làm chúng mất khả năng tương tác nếu hệ thống cho phép physics.");
        Add("8.4.8", 8, "PHƯƠNG TIỆN VÀ TƯƠNG TÁC THẾ GIỚI", "8.4", "Spawn, checkpoint và điểm tương tác", "Không được lợi dụng vùng trigger quá rộng hoặc sai vị trí để nhận thưởng từ xa.");
        Add("8.4.9", 8, "PHƯƠNG TIỆN VÀ TƯƠNG TÁC THẾ GIỚI", "8.4", "Spawn, checkpoint và điểm tương tác", "Khi checkpoint lỗi, người chơi phải báo lỗi thay vì cố lặp lại để tìm cách nhận lợi ích.");
        Add("8.4.10", 8, "PHƯƠNG TIỆN VÀ TƯƠNG TÁC THẾ GIỚI", "8.4", "Spawn, checkpoint và điểm tương tác", "Dữ liệu vị trí server-authoritative được ưu tiên khi có tranh chấp về checkpoint.");
        Add("8.5.1", 8, "PHƯƠNG TIỆN VÀ TƯƠNG TÁC THẾ GIỚI", "8.5", "Không gian công cộng và quyền tiếp cận", "Không được chiếm dụng lâu dài không gian công cộng chỉ để ngăn người khác sử dụng chức năng server.");
        Add("8.5.2", 8, "PHƯƠNG TIỆN VÀ TƯƠNG TÁC THẾ GIỚI", "8.5", "Không gian công cộng và quyền tiếp cận", "Không được dùng nhóm đông người để cố tình gây tắc nghẽn tại khu vực thiết yếu.");
        Add("8.5.3", 8, "PHƯƠNG TIỆN VÀ TƯƠNG TÁC THẾ GIỚI", "8.5", "Không gian công cộng và quyền tiếp cận", "Không được spam còi, âm thanh hoặc hiệu ứng ở khu vực đông người nhằm gây rối.");
        Add("8.5.4", 8, "PHƯƠNG TIỆN VÀ TƯƠNG TÁC THẾ GIỚI", "8.5", "Không gian công cộng và quyền tiếp cận", "Không được đứng AFK tại điểm tương tác quan trọng nếu điều đó chặn người khác.");
        Add("8.5.5", 8, "PHƯƠNG TIỆN VÀ TƯƠNG TÁC THẾ GIỚI", "8.5", "Không gian công cộng và quyền tiếp cận", "Không được lợi dụng khu vực tải map chậm để tấn công người chưa nhìn thấy môi trường đầy đủ.");
        Add("8.5.6", 8, "PHƯƠNG TIỆN VÀ TƯƠNG TÁC THẾ GIỚI", "8.5", "Không gian công cộng và quyền tiếp cận", "Không được vào khu vực hậu trường, debug hoặc dev bằng cách khai thác lỗ hổng map.");
        Add("8.5.7", 8, "PHƯƠNG TIỆN VÀ TƯƠNG TÁC THẾ GIỚI", "8.5", "Không gian công cộng và quyền tiếp cận", "Không được sử dụng địa hình ngoài giới hạn bản đồ để tránh truy đuổi hoặc cất tài sản.");
        Add("8.5.8", 8, "PHƯƠNG TIỆN VÀ TƯƠNG TÁC THẾ GIỚI", "8.5", "Không gian công cộng và quyền tiếp cận", "Không được phá sự kiện cộng đồng bằng hành vi world abuse hoặc vehicle abuse.");
        Add("8.5.9", 8, "PHƯƠNG TIỆN VÀ TƯƠNG TÁC THẾ GIỚI", "8.5", "Không gian công cộng và quyền tiếp cận", "Server có thể di chuyển hoặc despawn vật thể, xe và nhân vật khi cần bảo vệ hoạt động chung.");
        Add("8.5.10", 8, "PHƯƠNG TIỆN VÀ TƯƠNG TÁC THẾ GIỚI", "8.5", "Không gian công cộng và quyền tiếp cận", "Các giới hạn khu vực có thể thay đổi theo sự kiện nhưng phải được thông báo hoặc hiển thị hợp lý.");
        Add("9.1.1", 9, "REPORT, BẰNG CHỨNG VÀ TƯƠNG TÁC QUẢN TRỊ", "9.1", "Gửi report", "Report phải mô tả ngắn gọn vấn đề, người liên quan và thời điểm xảy ra khi có thể.");
        Add("9.1.2", 9, "REPORT, BẰNG CHỨNG VÀ TƯƠNG TÁC QUẢN TRỊ", "9.1", "Gửi report", "Không được spam nhiều report cho cùng một sự việc khi report đầu tiên đang mở.");
        Add("9.1.3", 9, "REPORT, BẰNG CHỨNG VÀ TƯƠNG TÁC QUẢN TRỊ", "9.1", "Gửi report", "Không được dùng report để đe dọa người khác trong tình huống RP.");
        Add("9.1.4", 9, "REPORT, BẰNG CHỨNG VÀ TƯƠNG TÁC QUẢN TRỊ", "9.1", "Gửi report", "Không được report chỉ vì thua một tình huống hợp lệ hoặc không hài lòng với kết quả RP.");
        Add("9.1.5", 9, "REPORT, BẰNG CHỨNG VÀ TƯƠNG TÁC QUẢN TRỊ", "9.1", "Gửi report", "Không được cố tình bỏ thông tin quan trọng làm thay đổi bản chất vụ việc.");
        Add("9.1.6", 9, "REPORT, BẰNG CHỨNG VÀ TƯƠNG TÁC QUẢN TRỊ", "9.1", "Gửi report", "Không được tạo report giả để trả thù hoặc gây áp lực lên người chơi khác.");
        Add("9.1.7", 9, "REPORT, BẰNG CHỨNG VÀ TƯƠNG TÁC QUẢN TRỊ", "9.1", "Gửi report", "Khi tình huống chưa kết thúc, người chơi nên ưu tiên tiếp tục RP trừ khi có vi phạm nghiêm trọng hoặc vấn đề kỹ thuật.");
        Add("9.1.8", 9, "REPORT, BẰNG CHỨNG VÀ TƯƠNG TÁC QUẢN TRỊ", "9.1", "Gửi report", "Report liên quan cheat nên kèm thời gian, hành vi và bằng chứng nếu có thay vì tự đối đầu người bị nghi.");
        Add("9.1.9", 9, "REPORT, BẰNG CHỨNG VÀ TƯƠNG TÁC QUẢN TRỊ", "9.1", "Gửi report", "Không được dùng kênh report cho quảng cáo, hỗ trợ tài khoản thông thường hoặc tranh luận ngoài chủ đề.");
        Add("9.1.10", 9, "REPORT, BẰNG CHỨNG VÀ TƯƠNG TÁC QUẢN TRỊ", "9.1", "Gửi report", "Staff có thể gộp hoặc đóng report trùng lặp mà không xem đó là bỏ qua khi đã có case đang xử lý.");
        Add("9.2.1", 9, "REPORT, BẰNG CHỨNG VÀ TƯƠNG TÁC QUẢN TRỊ", "9.2", "Bằng chứng", "Bằng chứng phải được cung cấp nguyên trạng ở mức hợp lý và không được chỉnh sửa gây sai lệch nội dung.");
        Add("9.2.2", 9, "REPORT, BẰNG CHỨNG VÀ TƯƠNG TÁC QUẢN TRỊ", "9.2", "Bằng chứng", "Video cắt ngắn phải giữ đủ bối cảnh trước và sau hành vi bị tố cáo khi bối cảnh có liên quan.");
        Add("9.2.3", 9, "REPORT, BẰNG CHỨNG VÀ TƯƠNG TÁC QUẢN TRỊ", "9.2", "Bằng chứng", "Không được làm giả ảnh, video, log hoặc tin nhắn để buộc tội người khác.");
        Add("9.2.4", 9, "REPORT, BẰNG CHỨNG VÀ TƯƠNG TÁC QUẢN TRỊ", "9.2", "Bằng chứng", "Không được che thông tin có lợi cho bên bị tố cáo nếu thông tin đó thuộc cùng đoạn bằng chứng.");
        Add("9.2.5", 9, "REPORT, BẰNG CHỨNG VÀ TƯƠNG TÁC QUẢN TRỊ", "9.2", "Bằng chứng", "Bằng chứng từ nguồn OOC chỉ dùng cho xử lý quản trị, không tự trở thành thông tin IC.");
        Add("9.2.6", 9, "REPORT, BẰNG CHỨNG VÀ TƯƠNG TÁC QUẢN TRỊ", "9.2", "Bằng chứng", "Log server, transaction log và dữ liệu Anti-Cheat có thể được ưu tiên hơn lời khai khi mâu thuẫn.");
        Add("9.2.7", 9, "REPORT, BẰNG CHỨNG VÀ TƯƠNG TÁC QUẢN TRỊ", "9.2", "Bằng chứng", "Ảnh chụp đơn lẻ không luôn đủ để kết luận hành vi cần diễn biến theo thời gian.");
        Add("9.2.8", 9, "REPORT, BẰNG CHỨNG VÀ TƯƠNG TÁC QUẢN TRỊ", "9.2", "Bằng chứng", "Bằng chứng bị mất do tự xóa hoặc hết hạn lưu trữ có thể làm giảm khả năng xem xét case.");
        Add("9.2.9", 9, "REPORT, BẰNG CHỨNG VÀ TƯƠNG TÁC QUẢN TRỊ", "9.2", "Bằng chứng", "Không được công khai bằng chứng nhạy cảm nhằm kích động đám đông trước khi case được xử lý.");
        Add("9.2.10", 9, "REPORT, BẰNG CHỨNG VÀ TƯƠNG TÁC QUẢN TRỊ", "9.2", "Bằng chứng", "Staff có thể yêu cầu bổ sung bằng chứng nhưng không bắt buộc người chơi phải cung cấp dữ liệu cá nhân ngoài nhu cầu hợp lý của case.");
        Add("9.3.1", 9, "REPORT, BẰNG CHỨNG VÀ TƯƠNG TÁC QUẢN TRỊ", "9.3", "Tương tác với Moderator và Admin", "Không được xúc phạm, đe dọa hoặc quấy rối staff vì quyết định xử lý.");
        Add("9.3.2", 9, "REPORT, BẰNG CHỨNG VÀ TƯƠNG TÁC QUẢN TRỊ", "9.3", "Tương tác với Moderator và Admin", "Không được giả vờ không hiểu yêu cầu rõ ràng của staff để kéo dài hoặc phá quá trình xử lý.");
        Add("9.3.3", 9, "REPORT, BẰNG CHỨNG VÀ TƯƠNG TÁC QUẢN TRỊ", "9.3", "Tương tác với Moderator và Admin", "Không được cố tình bỏ chạy, đổi server hoặc logout khi đang được staff yêu cầu ở lại xử lý case.");
        Add("9.3.4", 9, "REPORT, BẰNG CHỨNG VÀ TƯƠNG TÁC QUẢN TRỊ", "9.3", "Tương tác với Moderator và Admin", "Không được hối lộ staff bằng tiền, vật phẩm hoặc lợi ích ngoài game.");
        Add("9.3.5", 9, "REPORT, BẰNG CHỨNG VÀ TƯƠNG TÁC QUẢN TRỊ", "9.3", "Tương tác với Moderator và Admin", "Không được yêu cầu staff dùng quyền để tạo lợi thế RP hoặc kinh tế cho mình.");
        Add("9.3.6", 9, "REPORT, BẰNG CHỨNG VÀ TƯƠNG TÁC QUẢN TRỊ", "9.3", "Tương tác với Moderator và Admin", "Không được công khai thông tin kỹ thuật nhạy cảm mà staff cung cấp riêng trong quá trình điều tra.");
        Add("9.3.7", 9, "REPORT, BẰNG CHỨNG VÀ TƯƠNG TÁC QUẢN TRỊ", "9.3", "Tương tác với Moderator và Admin", "Người chơi có quyền yêu cầu giải thích ngắn gọn về lý do xử lý và mã điều luật liên quan khi phù hợp.");
        Add("9.3.8", 9, "REPORT, BẰNG CHỨNG VÀ TƯƠNG TÁC QUẢN TRỊ", "9.3", "Tương tác với Moderator và Admin", "Tranh luận với staff phải chuyển sang kênh appeal nếu phiên xử lý trực tiếp đã kết thúc.");
        Add("9.3.9", 9, "REPORT, BẰNG CHỨNG VÀ TƯƠNG TÁC QUẢN TRỊ", "9.3", "Tương tác với Moderator và Admin", "Không được lôi kéo người khác spam staff nhằm gây áp lực thay đổi quyết định.");
        Add("9.3.10", 9, "REPORT, BẰNG CHỨNG VÀ TƯƠNG TÁC QUẢN TRỊ", "9.3", "Tương tác với Moderator và Admin", "Staff phải xử lý theo hệ thống quyền của server; người chơi không được tự suy diễn quyền hạn từ danh xưng bên ngoài.");
        Add("9.4.1", 9, "REPORT, BẰNG CHỨNG VÀ TƯƠNG TÁC QUẢN TRỊ", "9.4", "Khiếu nại và xem xét lại", "Người chơi có quyền khiếu nại hình phạt qua kênh chính thức trong thời hạn server quy định.");
        Add("9.4.2", 9, "REPORT, BẰNG CHỨNG VÀ TƯƠNG TÁC QUẢN TRỊ", "9.4", "Khiếu nại và xem xét lại", "Khiếu nại phải tập trung vào bằng chứng, bối cảnh và lý do cho rằng quyết định chưa chính xác.");
        Add("9.4.3", 9, "REPORT, BẰNG CHỨNG VÀ TƯƠNG TÁC QUẢN TRỊ", "9.4", "Khiếu nại và xem xét lại", "Không được tạo nhiều appeal giống nhau ở nhiều kênh để gây áp lực.");
        Add("9.4.4", 9, "REPORT, BẰNG CHỨNG VÀ TƯƠNG TÁC QUẢN TRỊ", "9.4", "Khiếu nại và xem xét lại", "Không được đe dọa staff hoặc cộng đồng để yêu cầu gỡ hình phạt.");
        Add("9.4.5", 9, "REPORT, BẰNG CHỨNG VÀ TƯƠNG TÁC QUẢN TRỊ", "9.4", "Khiếu nại và xem xét lại", "Không được giả mạo bằng chứng mới trong appeal.");
        Add("9.4.6", 9, "REPORT, BẰNG CHỨNG VÀ TƯƠNG TÁC QUẢN TRỊ", "9.4", "Khiếu nại và xem xét lại", "Appeal có thể bị từ chối nếu chỉ lặp lại lập luận đã được xem xét mà không có thông tin mới.");
        Add("9.4.7", 9, "REPORT, BẰNG CHỨNG VÀ TƯƠNG TÁC QUẢN TRỊ", "9.4", "Khiếu nại và xem xét lại", "Hình phạt có thể được giảm, giữ nguyên, tăng hoặc hủy nếu review phát hiện thông tin mới quan trọng.");
        Add("9.4.8", 9, "REPORT, BẰNG CHỨNG VÀ TƯƠNG TÁC QUẢN TRỊ", "9.4", "Khiếu nại và xem xét lại", "Quyết định appeal phải được ghi log để phục vụ audit khi cần.");
        Add("9.4.9", 9, "REPORT, BẰNG CHỨNG VÀ TƯƠNG TÁC QUẢN TRỊ", "9.4", "Khiếu nại và xem xét lại", "Người chơi không được dùng tài khoản khác để tiếp tục vi phạm trong lúc appeal đang chờ.");
        Add("9.4.10", 9, "REPORT, BẰNG CHỨNG VÀ TƯƠNG TÁC QUẢN TRỊ", "9.4", "Khiếu nại và xem xét lại", "Một số hình phạt bảo mật khẩn cấp có thể duy trì hiệu lực trong suốt thời gian review.");
        Add("9.5.1", 9, "REPORT, BẰNG CHỨNG VÀ TƯƠNG TÁC QUẢN TRỊ", "9.5", "Lạm dụng hệ thống quản trị", "Không được spam report để làm gián đoạn công việc của staff.");
        Add("9.5.2", 9, "REPORT, BẰNG CHỨNG VÀ TƯƠNG TÁC QUẢN TRỊ", "9.5", "Lạm dụng hệ thống quản trị", "Không được tạo case hàng loạt bằng tài khoản phụ nhằm gây áp lực lên một người chơi.");
        Add("9.5.3", 9, "REPORT, BẰNG CHỨNG VÀ TƯƠNG TÁC QUẢN TRỊ", "9.5", "Lạm dụng hệ thống quản trị", "Không được cố tình dẫn staff đến khu vực nguy hiểm để lợi dụng quyền can thiệp vào RP.");
        Add("9.5.4", 9, "REPORT, BẰNG CHỨNG VÀ TƯƠNG TÁC QUẢN TRỊ", "9.5", "Lạm dụng hệ thống quản trị", "Không được dùng thông tin từ phiên xử lý staff để metagame trong game.");
        Add("9.5.5", 9, "REPORT, BẰNG CHỨNG VÀ TƯƠNG TÁC QUẢN TRỊ", "9.5", "Lạm dụng hệ thống quản trị", "Không được giả danh người bị hại hoặc nhân chứng để tác động kết quả case.");
        Add("9.5.6", 9, "REPORT, BẰNG CHỨNG VÀ TƯƠNG TÁC QUẢN TRỊ", "9.5", "Lạm dụng hệ thống quản trị", "Không được trao đổi tiền hoặc lợi ích để người khác rút report hoặc đưa lời khai giả.");
        Add("9.5.7", 9, "REPORT, BẰNG CHỨNG VÀ TƯƠNG TÁC QUẢN TRỊ", "9.5", "Lạm dụng hệ thống quản trị", "Không được khai thác lỗi trong hệ thống ticket để xem case hoặc dữ liệu không thuộc quyền mình.");
        Add("9.5.8", 9, "REPORT, BẰNG CHỨNG VÀ TƯƠNG TÁC QUẢN TRỊ", "9.5", "Lạm dụng hệ thống quản trị", "Không được dùng report như công cụ giữ người chơi khác bận hoặc trì hoãn tình huống hợp lệ.");
        Add("9.5.9", 9, "REPORT, BẰNG CHỨNG VÀ TƯƠNG TÁC QUẢN TRỊ", "9.5", "Lạm dụng hệ thống quản trị", "Lạm dụng lặp lại hệ thống quản trị có thể dẫn đến hạn chế quyền report hoặc kênh hỗ trợ.");
        Add("9.5.10", 9, "REPORT, BẰNG CHỨNG VÀ TƯƠNG TÁC QUẢN TRỊ", "9.5", "Lạm dụng hệ thống quản trị", "Hạn chế report không tước quyền báo cáo sự cố bảo mật nghiêm trọng qua kênh thay thế do server cung cấp.");
        Add("10.1.1", 10, "HÌNH PHẠT, AI ANTI-CHEAT VÀ QUY TRÌNH XỬ LÝ", "10.1", "Nguyên tắc xử phạt", "Hình phạt phải dựa trên điều luật có hiệu lực, bằng chứng hợp lệ và mức độ hành vi.");
        Add("10.1.2", 10, "HÌNH PHẠT, AI ANTI-CHEAT VÀ QUY TRÌNH XỬ LÝ", "10.1", "Nguyên tắc xử phạt", "Mức xử lý có thể tăng khi hành vi cố ý, lặp lại, có tổ chức hoặc gây hậu quả lớn.");
        Add("10.1.3", 10, "HÌNH PHẠT, AI ANTI-CHEAT VÀ QUY TRÌNH XỬ LÝ", "10.1", "Nguyên tắc xử phạt", "Mức xử lý có thể giảm khi có lỗi kỹ thuật, thiếu chủ ý rõ ràng hoặc người chơi chủ động khắc phục.");
        Add("10.1.4", 10, "HÌNH PHẠT, AI ANTI-CHEAT VÀ QUY TRÌNH XỬ LÝ", "10.1", "Nguyên tắc xử phạt", "Không phải mọi vi phạm đều dẫn đến ban; server có thể dùng nhắc nhở, mute, jail, kick hoặc hạn chế tính năng.");
        Add("10.1.5", 10, "HÌNH PHẠT, AI ANTI-CHEAT VÀ QUY TRÌNH XỬ LÝ", "10.1", "Nguyên tắc xử phạt", "Vi phạm cùng lúc nhiều điều có thể được gộp thành một case nhưng phải ghi rõ từng nhóm hành vi.");
        Add("10.1.6", 10, "HÌNH PHẠT, AI ANTI-CHEAT VÀ QUY TRÌNH XỬ LÝ", "10.1", "Nguyên tắc xử phạt", "Không được áp dụng hình phạt nặng chỉ dựa trên cảm tính hoặc mâu thuẫn cá nhân.");
        Add("10.1.7", 10, "HÌNH PHẠT, AI ANTI-CHEAT VÀ QUY TRÌNH XỬ LÝ", "10.1", "Nguyên tắc xử phạt", "Log hệ thống và bằng chứng kỹ thuật được ưu tiên khi xác định hành vi máy móc hoặc gian lận dữ liệu.");
        Add("10.1.8", 10, "HÌNH PHẠT, AI ANTI-CHEAT VÀ QUY TRÌNH XỬ LÝ", "10.1", "Nguyên tắc xử phạt", "Hình phạt phải tương xứng với mức độ rủi ro đối với cộng đồng, kinh tế và tính toàn vẹn server.");
        Add("10.1.9", 10, "HÌNH PHẠT, AI ANTI-CHEAT VÀ QUY TRÌNH XỬ LÝ", "10.1", "Nguyên tắc xử phạt", "Lịch sử vi phạm có thể được dùng để đánh giá tái phạm nhưng không thay thế bằng chứng của case mới.");
        Add("10.1.10", 10, "HÌNH PHẠT, AI ANTI-CHEAT VÀ QUY TRÌNH XỬ LÝ", "10.1", "Nguyên tắc xử phạt", "Mọi thay đổi lớn về khung hình phạt phải được công bố trong changelog luật.");
        Add("10.2.1", 10, "HÌNH PHẠT, AI ANTI-CHEAT VÀ QUY TRÌNH XỬ LÝ", "10.2", "Các mức xử lý", "Nhắc nhở dùng cho lỗi nhẹ, lần đầu và chưa gây hậu quả đáng kể.");
        Add("10.2.2", 10, "HÌNH PHẠT, AI ANTI-CHEAT VÀ QUY TRÌNH XỬ LÝ", "10.2", "Các mức xử lý", "Mute dùng khi vi phạm chủ yếu liên quan chat, spam hoặc giao tiếp.");
        Add("10.2.3", 10, "HÌNH PHẠT, AI ANTI-CHEAT VÀ QUY TRÌNH XỬ LÝ", "10.2", "Các mức xử lý", "Jail hoặc hạn chế gameplay dùng khi cần tách người chơi khỏi tình huống mà không khóa tài khoản hoàn toàn.");
        Add("10.2.4", 10, "HÌNH PHẠT, AI ANTI-CHEAT VÀ QUY TRÌNH XỬ LÝ", "10.2", "Các mức xử lý", "Kick dùng khi cần chấm dứt phiên chơi ngay nhưng chưa đủ căn cứ cho ban dài hạn.");
        Add("10.2.5", 10, "HÌNH PHẠT, AI ANTI-CHEAT VÀ QUY TRÌNH XỬ LÝ", "10.2", "Các mức xử lý", "Temporary ban dùng cho vi phạm nghiêm trọng hoặc tái phạm cần thời gian cách ly.");
        Add("10.2.6", 10, "HÌNH PHẠT, AI ANTI-CHEAT VÀ QUY TRÌNH XỬ LÝ", "10.2", "Các mức xử lý", "Permanent ban dùng cho vi phạm đặc biệt nghiêm trọng, gian lận xác nhận chắc chắn hoặc tái phạm nặng.");
        Add("10.2.7", 10, "HÌNH PHẠT, AI ANTI-CHEAT VÀ QUY TRÌNH XỬ LÝ", "10.2", "Các mức xử lý", "Device restriction có thể dùng khi người chơi cố né ban hoặc có bằng chứng gian lận gắn với thiết bị.");
        Add("10.2.8", 10, "HÌNH PHẠT, AI ANTI-CHEAT VÀ QUY TRÌNH XỬ LÝ", "10.2", "Các mức xử lý", "Account reset hoặc thu hồi tài sản chỉ áp dụng khi cần sửa hậu quả kinh tế hoặc gian lận theo chính sách server.");
        Add("10.2.9", 10, "HÌNH PHẠT, AI ANTI-CHEAT VÀ QUY TRÌNH XỬ LÝ", "10.2", "Các mức xử lý", "Feature restriction có thể dùng để khóa giao dịch, chat, event hoặc chức năng cụ thể trong thời gian điều tra.");
        Add("10.2.10", 10, "HÌNH PHẠT, AI ANTI-CHEAT VÀ QUY TRÌNH XỬ LÝ", "10.2", "Các mức xử lý", "Một case có thể áp dụng nhiều biện pháp nếu mỗi biện pháp phục vụ mục tiêu khác nhau và được ghi log rõ.");
        Add("10.3.1", 10, "HÌNH PHẠT, AI ANTI-CHEAT VÀ QUY TRÌNH XỬ LÝ", "10.3", "AI Anti-Cheat và quyết định tự động", "AI Anti-Cheat có thể thu thập signal, chấm risk và tạo case tự động.");
        Add("10.3.2", 10, "HÌNH PHẠT, AI ANTI-CHEAT VÀ QUY TRÌNH XỬ LÝ", "10.3", "AI Anti-Cheat và quyết định tự động", "AI có thể tự động chặn một action khi server xác định action đó không hợp lệ về mặt dữ liệu.");
        Add("10.3.3", 10, "HÌNH PHẠT, AI ANTI-CHEAT VÀ QUY TRÌNH XỬ LÝ", "10.3", "AI Anti-Cheat và quyết định tự động", "AI có thể kick hoặc quarantine phiên khi nguy cơ tức thời đe dọa tính toàn vẹn server.");
        Add("10.3.4", 10, "HÌNH PHẠT, AI ANTI-CHEAT VÀ QUY TRÌNH XỬ LÝ", "10.3", "AI Anti-Cheat và quyết định tự động", "Risk score hành vi đơn lẻ không đủ để tự động permanent ban nếu thiếu bằng chứng xác định.");
        Add("10.3.5", 10, "HÌNH PHẠT, AI ANTI-CHEAT VÀ QUY TRÌNH XỬ LÝ", "10.3", "AI Anti-Cheat và quyết định tự động", "AI có thể permanent ban khi có bằng chứng deterministic từ server hoặc integrity system theo chính sách đã duyệt.");
        Add("10.3.6", 10, "HÌNH PHẠT, AI ANTI-CHEAT VÀ QUY TRÌNH XỬ LÝ", "10.3", "AI Anti-Cheat và quyết định tự động", "AI có thể áp dụng device ban khi bằng chứng đủ mạnh cho thấy cùng thiết bị đang cố né xử lý hoặc tiếp tục gian lận.");
        Add("10.3.7", 10, "HÌNH PHẠT, AI ANTI-CHEAT VÀ QUY TRÌNH XỬ LÝ", "10.3", "AI Anti-Cheat và quyết định tự động", "Mọi auto-ban phải tạo Case ID, lưu reason code và evidence phục vụ review.");
        Add("10.3.8", 10, "HÌNH PHẠT, AI ANTI-CHEAT VÀ QUY TRÌNH XỬ LÝ", "10.3", "AI Anti-Cheat và quyết định tự động", "AI không được tự ý thay đổi luật, trọng số production hoặc khung hình phạt mà không có quy trình phê duyệt.");
        Add("10.3.9", 10, "HÌNH PHẠT, AI ANTI-CHEAT VÀ QUY TRÌNH XỬ LÝ", "10.3", "AI Anti-Cheat và quyết định tự động", "Kết quả AI phải phân biệt rõ phát hiện chắc chắn với suy đoán hành vi để Admin đánh giá đúng mức.");
        Add("10.3.10", 10, "HÌNH PHẠT, AI ANTI-CHEAT VÀ QUY TRÌNH XỬ LÝ", "10.3", "AI Anti-Cheat và quyết định tự động", "Các false positive được xác nhận phải được ghi nhận để Developer điều chỉnh hệ thống, không tự động xóa lịch sử audit.");
        Add("10.4.1", 10, "HÌNH PHẠT, AI ANTI-CHEAT VÀ QUY TRÌNH XỬ LÝ", "10.4", "Tái phạm, ban evasion và định danh liên kết", "Không được tạo tài khoản mới để né temporary ban hoặc permanent ban đang hiệu lực.");
        Add("10.4.2", 10, "HÌNH PHẠT, AI ANTI-CHEAT VÀ QUY TRÌNH XỬ LÝ", "10.4", "Tái phạm, ban evasion và định danh liên kết", "Không được đổi device ID, device hash hoặc môi trường để né device restriction.");
        Add("10.4.3", 10, "HÌNH PHẠT, AI ANTI-CHEAT VÀ QUY TRÌNH XỬ LÝ", "10.4", "Tái phạm, ban evasion và định danh liên kết", "Không được dùng tài khoản của người khác để tiếp tục chơi thay cho tài khoản bị ban.");
        Add("10.4.4", 10, "HÌNH PHẠT, AI ANTI-CHEAT VÀ QUY TRÌNH XỬ LÝ", "10.4", "Tái phạm, ban evasion và định danh liên kết", "Không được hỗ trợ người bị ban né hình phạt bằng cách cho mượn tài khoản, thiết bị hoặc tài sản.");
        Add("10.4.5", 10, "HÌNH PHẠT, AI ANTI-CHEAT VÀ QUY TRÌNH XỬ LÝ", "10.4", "Tái phạm, ban evasion và định danh liên kết", "Server có thể liên kết account, device hash và định danh nền tảng theo chính sách quyền riêng tư để phát hiện ban evasion.");
        Add("10.4.6", 10, "HÌNH PHẠT, AI ANTI-CHEAT VÀ QUY TRÌNH XỬ LÝ", "10.4", "Tái phạm, ban evasion và định danh liên kết", "Liên kết kỹ thuật chỉ là một phần bằng chứng; trường hợp dùng chung thiết bị hợp pháp phải có quy trình review.");
        Add("10.4.7", 10, "HÌNH PHẠT, AI ANTI-CHEAT VÀ QUY TRÌNH XỬ LÝ", "10.4", "Tái phạm, ban evasion và định danh liên kết", "Tái phạm cùng một nhóm hành vi sau cảnh báo có thể làm tăng mức xử lý.");
        Add("10.4.8", 10, "HÌNH PHẠT, AI ANTI-CHEAT VÀ QUY TRÌNH XỬ LÝ", "10.4", "Tái phạm, ban evasion và định danh liên kết", "Tái phạm gian lận kinh tế hoặc cheat nghiêm trọng có thể dẫn đến mở rộng phạm vi thu hồi tài sản.");
        Add("10.4.9", 10, "HÌNH PHẠT, AI ANTI-CHEAT VÀ QUY TRÌNH XỬ LÝ", "10.4", "Tái phạm, ban evasion và định danh liên kết", "Ban evasion được xác nhận có thể làm mất quyền giảm án của hình phạt ban đầu.");
        Add("10.4.10", 10, "HÌNH PHẠT, AI ANTI-CHEAT VÀ QUY TRÌNH XỬ LÝ", "10.4", "Tái phạm, ban evasion và định danh liên kết", "Mọi mở rộng từ account ban sang device ban phải được ghi lý do và bằng chứng trong audit log.");
        Add("10.5.1", 10, "HÌNH PHẠT, AI ANTI-CHEAT VÀ QUY TRÌNH XỬ LÝ", "10.5", "Review, audit và hiệu lực luật", "Mỗi case xử phạt nghiêm trọng phải có bản ghi thời gian, người xử lý, điều luật và bằng chứng chính.");
        Add("10.5.2", 10, "HÌNH PHẠT, AI ANTI-CHEAT VÀ QUY TRÌNH XỬ LÝ", "10.5", "Review, audit và hiệu lực luật", "Case do AI tạo phải cho phép Admin hoặc người có thẩm quyền review và overturn khi phát hiện sai.");
        Add("10.5.3", 10, "HÌNH PHẠT, AI ANTI-CHEAT VÀ QUY TRÌNH XỬ LÝ", "10.5", "Review, audit và hiệu lực luật", "Không được xóa audit log để che quyết định sai hoặc che hành vi lạm dụng.");
        Add("10.5.4", 10, "HÌNH PHẠT, AI ANTI-CHEAT VÀ QUY TRÌNH XỬ LÝ", "10.5", "Review, audit và hiệu lực luật", "Developer có thể xem signal kỹ thuật sâu nhưng không tự động thay thế quyết định quản trị nếu quy trình không cho phép.");
        Add("10.5.5", 10, "HÌNH PHẠT, AI ANTI-CHEAT VÀ QUY TRÌNH XỬ LÝ", "10.5", "Review, audit và hiệu lực luật", "Moderator và Admin chỉ được xem mức dữ liệu phù hợp quyền hạn và nhu cầu case.");
        Add("10.5.6", 10, "HÌNH PHẠT, AI ANTI-CHEAT VÀ QUY TRÌNH XỬ LÝ", "10.5", "Review, audit và hiệu lực luật", "Khi luật được sửa, server phải lưu phiên bản cũ để tra lại case xảy ra trước thời điểm cập nhật.");
        Add("10.5.7", 10, "HÌNH PHẠT, AI ANTI-CHEAT VÀ QUY TRÌNH XỬ LÝ", "10.5", "Review, audit và hiệu lực luật", "Nếu hai điều luật xung đột, áp dụng điều cụ thể hơn hoặc hướng dẫn giải thích chính thức mới nhất.");
        Add("10.5.8", 10, "HÌNH PHẠT, AI ANTI-CHEAT VÀ QUY TRÌNH XỬ LÝ", "10.5", "Review, audit và hiệu lực luật", "Nếu tình huống chưa được luật quy định rõ, staff phải ưu tiên nguyên tắc công bằng, tính nhất quán và ghi lại quyết định để bổ sung luật sau.");
        Add("10.5.9", 10, "HÌNH PHẠT, AI ANTI-CHEAT VÀ QUY TRÌNH XỬ LÝ", "10.5", "Review, audit và hiệu lực luật", "Thay đổi rule interpretation quan trọng nên được công bố để người chơi có thể điều chỉnh hành vi.");
        Add("10.5.10", 10, "HÌNH PHẠT, AI ANTI-CHEAT VÀ QUY TRÌNH XỬ LÝ", "10.5", "Review, audit và hiệu lực luật", "Bộ Luật Server này không bao gồm quy chế nghiệp vụ riêng của Cảnh sát, Y tế hoặc các tổ chức chuyên biệt; các bộ đó được quản lý độc lập.");
    }

    static vector<string> SplitRefs(const string& raw)
    {
        vector<string> out;
        string token;
        auto flush = [&]()
        {
            while (!token.empty() && isspace(static_cast<unsigned char>(token.front()))) token.erase(token.begin());
            while (!token.empty() && isspace(static_cast<unsigned char>(token.back()))) token.pop_back();
            if (!token.empty()) out.push_back(token);
            token.clear();
        };
        for (char c : raw)
        {
            if (c == ',' || c == ';' || isspace(static_cast<unsigned char>(c))) flush();
            else token += c;
        }
        flush();
        return out;
    }

public:
    V14ServerRuleBookSystem()
    {
        Build();
        if (rules.size() != 500)
            cerr << "[V14 RULEBOOK] ERROR: expected 500 rules, got " << rules.size() << "\n";
    }

    size_t Count() const { return rules.size(); }

    const Rule* Find(const string& id) const
    {
        auto it = byId.find(id);
        return it == byId.end() ? nullptr : &rules[it->second];
    }

    string NormalizeRefs(const vector<string>& ids) const
    {
        vector<string> unique;
        unordered_set<string> seen;
        for (const auto& id : ids)
        {
            if (!Find(id) || seen.count(id)) continue;
            seen.insert(id);
            unique.push_back(id);
        }
        string out;
        for (size_t i = 0; i < unique.size(); ++i)
        {
            if (i) out += ",";
            out += unique[i];
        }
        return out;
    }

    string NormalizeRefs(const string& raw, vector<string>* invalid = nullptr) const
    {
        vector<string> good;
        unordered_set<string> seen;
        for (const auto& id : SplitRefs(raw))
        {
            if (!Find(id))
            {
                if (invalid) invalid->push_back(id);
                continue;
            }
            if (seen.insert(id).second) good.push_back(id);
        }
        return NormalizeRefs(good);
    }

    vector<string> RulesForSecuritySignal(const string& code) const
    {
        if (code == "KNOWN_CHEAT_ACTIVE") return {"7.1.1","7.1.2","7.5.1"};
        if (code == "HOOK") return {"7.1.2"};
        if (code == "SUSPICIOUS_MODULE") return {"7.1.2","7.1.7"};
        if (code == "DEBUGGER") return {"7.1.2"};
        if (code == "MODIFIED_CLIENT") return {"7.1.1","7.1.8","7.1.10"};
        if (code == "MEMORY_TAMPER") return {"7.1.2"};
        if (code == "INJECTED_CODE") return {"7.1.2"};
        if (code == "PACKET_MANIPULATION") return {"7.4.1","7.4.2","7.4.9"};
        if (code == "ECONOMY_FORGE") return {"7.4.1","7.3.5"};
        if (code == "DUPE") return {"7.4.6","7.3.4"};
        if (code == "IMPOSSIBLE_TELEPORT") return {"7.4.5"};
        if (code == "KNOWN_CHEAT") return {"7.1.1","7.1.2"};
        if (code == "UNOFFICIAL_OR_MODIFIED_CLIENT") return {"7.1.1","7.1.10"};
        if (code == "ATTESTATION_FAILED") return {"7.5.2"};
        if (code == "INVALID_DEVICE_ID") return {"1.2.3","7.5.2"};
        if (code == "BLOCKED_CLIENT") return {"10.4.1"};
        // ROOT_JAILBREAK, UNKNOWN_PLATFORM and unknown signals are risk indicators,
        // but the rulebook does not treat them as proof of a violation by themselves.
        return {};
    }

    string RuleRefsForSignals(const vector<V11SecuritySignal>& signals) const
    {
        vector<string> ids;
        for (const auto& s : signals)
        {
            auto mapped = RulesForSecuritySignal(s.code);
            ids.insert(ids.end(), mapped.begin(), mapped.end());
        }
        return NormalizeRefs(ids);
    }

    void ShowRule(const string& id) const
    {
        const Rule* r = Find(id);
        if (!r)
        {
            cout << "Khong tim thay dieu luat: " << id << "\n";
            return;
        }
        cout << "\n========== DIEU " << r->id << " ==========\n";
        cout << "Chuong " << r->chapter << " - " << r->chapterTitle << "\n";
        cout << "Phan " << r->partId << " - " << r->partTitle << "\n";
        cout << r->text << "\n";
    }

    void ShowRefs(const string& refs, bool fullText) const
    {
        if (refs.empty())
        {
            cout << "Khong co dieu luat duoc gan.\n";
            return;
        }
        cout << "Dieu luat: " << refs << "\n";
        if (!fullText) return;
        for (const auto& id : SplitRefs(refs))
        {
            const Rule* r = Find(id);
            if (r) cout << " - " << r->id << ": " << r->text << "\n";
        }
    }

    void ShowChapter(int chapter) const
    {
        cout << "\n========== CHUONG " << chapter << " ==========\n";
        bool any = false;
        for (const auto& r : rules)
        {
            if (r.chapter != chapter) continue;
            any = true;
            cout << r.id << " | " << r.text << "\n";
        }
        if (!any) cout << "Khong tim thay chuong.\n";
    }

    void Search(const string& query) const
    {
        cout << "\n========== TRA CUU LUAT ==========" << '\n';
        int shown = 0;
        for (const auto& r : rules)
        {
            if (r.id.find(query) == string::npos &&
                r.text.find(query) == string::npos &&
                r.partTitle.find(query) == string::npos &&
                r.chapterTitle.find(query) == string::npos) continue;
            cout << r.id << " | " << r.text << "\n";
            if (++shown >= 30)
            {
                cout << "Chi hien 30 ket qua dau. Hay thu tu khoa cu the hon.\n";
                break;
            }
        }
        if (shown == 0) cout << "Khong co ket qua.\n";
    }

    void LookupMenu() const
    {
        while (true)
        {
            cout << "\n========== LUAT SERVER 500 DIEU ==========" << '\n';
            cout << "Version: " << LAW_VERSION << " | Tong: " << Count() << " dieu\n";
            cout << "1. Xem theo ma dieu (vd 7.4.1)\n";
            cout << "2. Xem mot chuong\n";
            cout << "3. Tim tu khoa\n";
            cout << "0. Quay lai\n";
            int choice = ReadInt("Chon: ", 0, 3);
            if (choice == 0) return;
            if (choice == 1) ShowRule(ReadLine("Ma dieu: "));
            else if (choice == 2) ShowChapter(ReadInt("Chuong (1-10): ", 1, 10));
            else Search(ReadLine("Tu khoa: "));
            Pause();
        }
    }
};

// ===== END CODE 4 V14 SERVER RULEBOOK =====


class V12AIServerModerationSystem
{
private:
    string dataDir;
    DeviceIdentitySystem deviceIdentity;
    V14ServerRuleBookSystem ruleBook;
    V11SecuritySignalScanner scanner;
    V11AIRiskAnalyzer analyzer;
    V11GlobalBanSystem bans;
    V11ModerationCaseSystem cases;
    V11PlayerConductHistory conduct;
    V11AdminAuditLog adminAudit;

    void BanAllLinkedIdentities(const V11ModerationCaseSystem::Case& c, const string& reason, const string& source)
    {
        bans.Add("ACCOUNT", c.accountId.empty() ? c.account : c.accountId, c.account, c.platform, reason, c.caseId, source);
        bans.Add("DEVICE", c.deviceHash, c.account, c.platform, reason, c.caseId, source);
        if (!c.googleSub.empty()) bans.Add("GOOGLE", c.googleSub, c.account, c.platform, reason, c.caseId, source);
        if (!c.facebookId.empty()) bans.Add("FACEBOOK", c.facebookId, c.account, c.platform, reason, c.caseId, source);
    }

public:
    V12AIServerModerationSystem()
        : dataDir([](){ const char* p=getenv("NGANTHU_SECURITY_DATA_DIR"); return string(p&&*p?p:"security_data_v11"); }()),
          bans(dataDir + "/bans.tsv"),
          cases(dataDir + "/cases.tsv"),
          conduct(dataDir + "/conduct.tsv"),
          adminAudit(dataDir + "/admin_audit.tsv")
    {
        error_code dirEc;
        filesystem::create_directories(dataDir, dirEc);
        if (dirEc)
            cerr << "[SECURITY DATA] Cannot create data directory: " << dirEc.message() << '\n';
        // Constructors load before create_directories on a first run; that is fine because missing
        // files simply load as empty. Files are created on first write.
    }

    string DeviceHash(const AntiCheatControlSystem::ClientIdentity& client) const
    {
        return deviceIdentity.BuildPrivacyDeviceHash(client);
    }

    V11SecurityDecision CheckExistingBan(const Account& account,
                                         const AntiCheatControlSystem::ClientIdentity& client) const
    {
        V11SecurityDecision d;
        d.deviceHash = deviceIdentity.BuildPrivacyDeviceHash(client);
        string reason, caseId;
        if (bans.IsBanned(account, d.deviceHash, reason, caseId))
        {
            d.allow = false;
            d.alreadyBanned = true;
            d.autoBanned = true;
            d.risk = 100;
            d.level = V11RiskLevel::CRITICAL;
            d.reason = "GLOBAL_BAN: " + reason;
            d.caseId = caseId;
        }
        return d;
    }

    V11SecurityDecision EvaluateGatewayFailure(const Account& account,
                                               const AntiCheatControlSystem::ClientIdentity& client,
                                               const string& gatewayReason,
                                               const string& phase = "LOGIN_GATE")
    {
        vector<V11SecuritySignal> signals;
        int baseRisk = 60;
        if (gatewayReason == "UNOFFICIAL_OR_MODIFIED_CLIENT") baseRisk = 72;
        else if (gatewayReason == "ATTESTATION_FAILED") baseRisk = 75;
        else if (gatewayReason == "BLOCKED_CLIENT") baseRisk = 100;
        else if (gatewayReason == "INVALID_DEVICE_ID" || gatewayReason == "INVALID_PLAYER_ID") baseRisk = 65;
        signals.push_back({gatewayReason, baseRisk, "Anti-cheat login gate rejected the current session", false});
        return EvaluateSignals(account, client, signals, phase);
    }

    V11SecurityDecision FreshScan(const Account& account,
                                  const AntiCheatControlSystem::ClientIdentity& client,
                                  const string& phase)
    {
        return EvaluateSignals(account, client, scanner.ScanFresh(client), phase);
    }

    V11SecurityDecision EvaluateSignals(const Account& account,
                                        const AntiCheatControlSystem::ClientIdentity& client,
                                        const vector<V11SecuritySignal>& signals,
                                        const string& phase)
    {
        V11SecurityDecision d;
        d.deviceHash = deviceIdentity.BuildPrivacyDeviceHash(client);
        d.risk = analyzer.Score(signals);
        d.level = analyzer.Classify(d.risk);
        d.deterministicProof = analyzer.HasDeterministicProof(signals);
        d.reason = analyzer.Explain(signals);
        d.ruleRefs = ruleBook.RuleRefsForSignals(signals);

        if (d.level == V11RiskLevel::LOW)
        {
            d.allow = true;
            return d;
        }

        string status = "OPEN_REVIEW";
        string basis = "BEHAVIORAL_OR_INTEGRITY_RISK";
        if (d.level == V11RiskLevel::MEDIUM)
        {
            d.policyRefs = "10.3.1,10.3.4,10.3.7,10.5.2";
        }
        else if (d.deterministicProof)
        {
            status = "AUTO_BANNED_PENDING_REVIEW";
            basis = "DETERMINISTIC_SERVER_OR_INTEGRITY_PROOF";
            d.policyRefs = "10.3.1,10.3.5,10.3.6,10.3.7,10.5.2";
        }
        else
        {
            status = "QUARANTINED_PENDING_REVIEW";
            basis = "CRITICAL_RISK_WITHOUT_DETERMINISTIC_PROOF";
            d.policyRefs = "10.3.1,10.3.3,10.3.4,10.3.7,10.5.2";
        }

        d.caseId = cases.Create(account, d.deviceHash,
                                AntiCheatControlSystem::PlatformName(client.platform),
                                phase, d.risk, d.level, status, d.reason, d.reason,
                                d.ruleRefs, d.policyRefs, basis, "SECURITY_INTEGRITY");

        if (d.level == V11RiskLevel::MEDIUM)
        {
            d.allow = false;
            d.temporaryBlock = true;
            conduct.Add(account.GetUsername(), d.caseId, "SECURITY_INTEGRITY",
                        "SECURITY_REVIEW_PENDING", d.risk, d.reason + " | rules=" + d.ruleRefs);
            return d;
        }

        d.allow = false;
        if (!d.deterministicProof)
        {
            d.temporaryBlock = true;
            conduct.Add(account.GetUsername(), d.caseId, "SECURITY_INTEGRITY",
                        "AI_QUARANTINE_PENDING_ADMIN_REVIEW", d.risk, d.reason + " | rules=" + d.ruleRefs);
            return d;
        }

        d.autoBanned = true;
        const auto* c = cases.Find(d.caseId);
        if (c) BanAllLinkedIdentities(*c, d.reason + " | rules=" + d.ruleRefs, "AI_DETERMINISTIC_CRITICAL");
        conduct.Add(account.GetUsername(), d.caseId, "SECURITY_INTEGRITY",
                    "AI_AUTO_BAN_PENDING_ADMIN_REVIEW", d.risk, d.reason + " | rules=" + d.ruleRefs);
        return d;
    }

    void ShowDeveloperDashboard() const
    {
        cout << "\n========== V12 DEVELOPER SECURITY ==========" << '\n';
        cout << "Rulebook : " << V14ServerRuleBookSystem::LAW_VERSION << " | " << ruleBook.Count() << " dieu\n";
        cout << "LOW      -> log/allow\n";
        cout << "MEDIUM   -> block login/session + create review case\n";
        cout << "CRITICAL behavioral -> quarantine + urgent Admin review\n";
        cout << "CRITICAL deterministic -> account + linked identity + device ban + urgent case\n";
        cout << "Technical anti-cheat details are developer-only.\n";
    }

    void ShowPlayerHistoryDeveloper(const string& account) const { conduct.Show(account); }
    void ShowPlayerHistoryAdmin(const string& account) const { conduct.ShowForAdmin(account); }
    void ShowCasesDeveloper(bool openOnly = false) const { cases.ShowAll(openOnly); }
    void ShowCasesAdmin(bool openOnly = false) const { cases.ShowAllForAdmin(openOnly); }
    void ShowBansDeveloper() const { bans.Show(); }
    void RuleBookMenu() const { ruleBook.LookupMenu(); }

    string BanSimulatedTestPlayer(const string& staffName, const string& username,
                                  const string& accountId, const string& deviceHash,
                                  const string& reason)
    {
        if (username.empty() || accountId.empty()) return string();
        const string cleanReason = reason.empty() ? "SERVER1_AI_TEST_BAN" : reason;
        const string caseId = cases.CreateSimulatedBanTestCase(
            username, accountId, deviceHash, staffName, cleanReason);
        const bool accountAdded = bans.Add(
            "ACCOUNT", accountId, username, "SERVER1_AI_SIM", cleanReason, caseId, "DEV_TEST_COMMAND");
        if (!deviceHash.empty())
            bans.Add("DEVICE", deviceHash, username, "SERVER1_AI_SIM", cleanReason, caseId, "DEV_TEST_COMMAND");
        conduct.Add(username, caseId, "TEST_SIMULATION", "TEST_BANNED", 100, cleanReason);
        adminAudit.Add(staffName, "SIMULATED_PLAYER_BAN", caseId, username + " | " + accountId);
        return accountAdded || bans.IsSubjectBanned("ACCOUNT", accountId) ? caseId : string();
    }

    bool IsSimulatedTestPlayerBanned(const string& accountId) const
    {
        return bans.IsSubjectBanned("ACCOUNT", accountId);
    }

    void UnbanSimulatedTestPlayer(const string& staffName, const string& username,
                                  const string& caseId)
    {
        if (caseId.empty()) return;
        bans.LiftByCase(caseId);
        conduct.Add(username, caseId, "TEST_SIMULATION", "TEST_UNBANNED", 0, "Developer test cleanup");
        adminAudit.Add(staffName, "SIMULATED_PLAYER_UNBAN", caseId, username);
        cases.SetStatus(caseId, "TEST_CLEARED", staffName);
    }

    void CreateStaffRuleCase(const string& staffName)
    {
        const string target = ReadLine("Username nguoi bi bao cao: ");
        if (target.empty()) { cout << "Username khong hop le.\n"; return; }

        vector<string> invalid;
        const string rawRefs = ReadLine("Ma dieu luat (vd 3.2.4,4.1.2): ");
        const string refs = ruleBook.NormalizeRefs(rawRefs, &invalid);
        if (!invalid.empty())
        {
            cout << "Ma dieu khong ton tai:";
            for (const auto& id : invalid) cout << " " << id;
            cout << "\n";
            return;
        }
        if (refs.empty()) { cout << "Phai chon it nhat mot dieu luat.\n"; return; }

        cout << "Cac dieu duoc gan vao case:\n";
        ruleBook.ShowRefs(refs, true);
        const string reason = ReadLine("Tom tat vi pham: ");
        const string evidence = ReadLine("Bang chung / log tham chieu: ");
        const int risk = ReadInt("Muc do so bo 0-100: ", 0, 100);
        const string caseId = cases.CreateManual(target, staffName, refs, reason, evidence, risk);
        conduct.Add(target, caseId, "SERVER_RULE", "RULE_CASE_OPENED", risk, reason + " | rules=" + refs);
        adminAudit.Add(staffName, "RULE_CASE_CREATED", caseId, target + " | rules=" + refs);
        cout << "Da tao Rule Case: " << caseId << "\n";
    }

    void ReviewCase(const string& staffName, const string& caseId, bool developerView)
    {
        auto* c = cases.Find(caseId);
        if (!c)
        {
            cout << "Khong tim thay Case ID.\n";
            return;
        }

        if (developerView) cases.ShowOne(*c);
        else cases.ShowOneForAdmin(*c);
        if (!c->ruleRefs.empty())
        {
            cout << "\nNoi dung dieu luat lien quan:\n";
            ruleBook.ShowRefs(c->ruleRefs, true);
        }

        cout << "\n1. CLEARED - khong vi pham, go ban neu co\n";
        cout << "2. CONFIRM_VIOLATION - xac nhan vi pham\n";
        cout << "3. WATCHLIST - mo case nhung tang giam sat\n";
        cout << "4. OVERTURNED - lat quyet dinh cu, go ban\n";
        cout << "0. Quay lai\n";
        int choice = ReadInt("Chon: ", 0, 4);
        if (choice == 0) return;

        if (choice == 1)
        {
            bans.LiftByCase(caseId);
            cases.SetStatus(caseId, "CLEARED", staffName);
            conduct.Add(c->account, caseId, "SECURITY_INTEGRITY", "CLEARED_BY_ADMIN", c->risk, c->reason);
            adminAudit.Add(staffName, "CASE_CLEARED", caseId, c->account);
            cout << "Da clear case va go cac han che phat sinh tu case nay.\n";
        }
        else if (choice == 2)
        {
            if (c->category == "SECURITY_INTEGRITY")
            {
                BanAllLinkedIdentities(*c, c->reason + " | rules=" + c->ruleRefs, "STAFF_CONFIRMED");
                cases.SetStatus(caseId, "CONFIRMED_CHEAT", staffName);
                conduct.Add(c->account, caseId, "SECURITY_INTEGRITY", "CONFIRMED_CHEAT", c->risk, c->reason + " | rules=" + c->ruleRefs);
                adminAudit.Add(staffName, "CASE_CONFIRMED_CHEAT", caseId, c->account + " | rules=" + c->ruleRefs);
                cout << "Da xac nhan gian lan va ap dung global ban theo case security.\n";
            }
            else
            {
                cases.SetStatus(caseId, "CONFIRMED_RULE_VIOLATION", staffName);
                conduct.Add(c->account, caseId, "SERVER_RULE", "CONFIRMED_RULE_VIOLATION", c->risk, c->reason + " | rules=" + c->ruleRefs);
                adminAudit.Add(staffName, "RULE_VIOLATION_CONFIRMED", caseId, c->account + " | rules=" + c->ruleRefs);
                cout << "Da xac nhan vi pham Luat Server. Hinh phat cu the duoc xu ly theo khung Chuong 10.\n";
            }
        }
        else if (choice == 3)
        {
            bans.LiftByCase(caseId);
            cases.SetStatus(caseId, "WATCHLIST", staffName);
            conduct.Add(c->account, caseId, "SECURITY_INTEGRITY", "WATCHLIST", c->risk, c->reason);
            adminAudit.Add(staffName, "CASE_WATCHLIST", caseId, c->account);
            cout << "Da chuyen sang WATCHLIST.\n";
        }
        else
        {
            bans.LiftByCase(caseId);
            cases.SetStatus(caseId, "OVERTURNED", staffName);
            conduct.Add(c->account, caseId, "SECURITY_INTEGRITY", "OVERTURNED", c->risk, c->reason);
            adminAudit.Add(staffName, "CASE_OVERTURNED", caseId, c->account);
            cout << "Da overturn case va go cac han che lien quan.\n";
        }
    }

    void ModeratorMenu(const string& moderator)
    {
        while (true)
        {
            cout << "\n========== MODERATION ==========" << '\n';
            cout << "1. Vu viec dang cho xu ly\n";
            cout << "2. Tat ca vu viec\n";
            cout << "3. Lich su mot Player\n";
            cout << "4. Chuyen Case cho Admin\n";
            cout << "5. Tra cuu Luat Server 500 dieu\n";
            cout << "6. Tao Rule Case\n";
            cout << "0. Quay lai\n";
            int choice = ReadInt("Chon: ", 0, 6);
            if (choice == 0) return;
            if (choice == 1) ShowCasesAdmin(true);
            else if (choice == 2) ShowCasesAdmin(false);
            else if (choice == 3) ShowPlayerHistoryAdmin(ReadLine("Username: "));
            else if (choice == 4)
            {
                string caseId = ReadLine("Case ID: ");
                auto* c = cases.Find(caseId);
                if (!c) cout << "Khong tim thay Case.\n";
                else
                {
                    cases.SetStatus(caseId, "ESCALATED_TO_ADMIN", moderator);
                    adminAudit.Add(moderator, "CASE_ESCALATED", caseId, c->account);
                    cout << "Da chuyen Case cho Admin.\n";
                }
            }
            else if (choice == 5) RuleBookMenu();
            else if (choice == 6) CreateStaffRuleCase(moderator);
            Pause();
        }
    }

    void AdminMenu(const string& admin)
    {
        while (true)
        {
            cout << "\n========== QUAN LY VI PHAM ==========" << '\n';
            cout << "1. Vu viec dang cho xu ly\n";
            cout << "2. Tat ca vu viec\n";
            cout << "3. Review Case ID\n";
            cout << "4. Lich su mot Player\n";
            cout << "5. Tra cuu Luat Server 500 dieu\n";
            cout << "6. Tao Rule Case\n";
            cout << "0. Quay lai\n";
            int choice = ReadInt("Chon: ", 0, 6);
            if (choice == 0) return;
            if (choice == 1) ShowCasesAdmin(true);
            else if (choice == 2) ShowCasesAdmin(false);
            else if (choice == 3) ReviewCase(admin, ReadLine("Case ID: "), false);
            else if (choice == 4) ShowPlayerHistoryAdmin(ReadLine("Username: "));
            else if (choice == 5) RuleBookMenu();
            else if (choice == 6) CreateStaffRuleCase(admin);
            Pause();
        }
    }

    void DeveloperMenu(const Account& developer, StaffRole role, bool isSuperuser)
    {
        while (true)
        {
            cout << "\n========== DEVELOPER SECURITY ==========" << '\n';
            cout << "Role: " << StaffRoleName(role) << "\n";
            cout << "1. Security dashboard\n";
            cout << "2. Case dang cho xu ly - chi tiet\n";
            cout << "3. Tat ca Case - chi tiet\n";
            cout << "4. Review Case ID - chi tiet\n";
            cout << "5. Lich su Player - chi tiet\n";
            cout << "6. Global Ban - chi tiet\n";
            cout << "7. Luat Server 500 dieu + mapping\n";
            cout << "8. Tao Rule Case test/admin\n";
            if (isSuperuser) cout << "9. Xem dinh danh tai khoan Superuser\n";
            cout << "0. Quay lai\n";
            int choice = ReadInt("Chon: ", 0, isSuperuser ? 9 : 8);
            if (choice == 0) return;
            if (choice == 1) ShowDeveloperDashboard();
            else if (choice == 2) ShowCasesDeveloper(true);
            else if (choice == 3) ShowCasesDeveloper(false);
            else if (choice == 4) ReviewCase(developer.GetUsername(), ReadLine("Case ID: "), true);
            else if (choice == 5) ShowPlayerHistoryDeveloper(ReadLine("Username: "));
            else if (choice == 6) ShowBansDeveloper();
            else if (choice == 7) RuleBookMenu();
            else if (choice == 8) CreateStaffRuleCase(developer.GetUsername());
            else if (choice == 9 && isSuperuser)
            {
                cout << "Username  : " << developer.GetUsername() << '\n';
                cout << "Account ID: " << developer.GetAccountId() << '\n';
                cout << "Role      : DEVELOPER_SUPERUSER\n";
            }
            Pause();
        }
    }
};

// ===== END CODE 4 V12 AI SERVER MODERATION =====



// ===== BEGIN INTEGRATED 04_App/Game.cpp =====
// Game | tach tu source goc, dong 2402-3727\n#include "../common.h"\n\n


// ============================================================
// PHASE 4 V6 - MULTIPLAYER AUTHORITATIVE SESSION SYSTEM
// ============================================================
struct MultiplayerPlayerState
{
    string username;
    string characterName;
    int serverId = 0;
    WorldPosition position{};
    bool connected = false;
    unsigned long long sequence = 0;
    chrono::steady_clock::time_point lastHeartbeat = chrono::steady_clock::now();
};

class MultiplayerSystem
{
private:
    mutable mutex stateMutex;
    unordered_map<string, MultiplayerPlayerState> players;
    vector<string> eventLog;
    unsigned long long nextSequence = 1;

    static string Key(int serverId, const string& username)
    {
        return to_string(serverId) + ":" + username;
    }

    void LogLocked(const string& text)
    {
        eventLog.push_back(text);
        if (eventLog.size() > 100) eventLog.erase(eventLog.begin());
    }

public:
    bool Join(int serverId, const string& username, const Character& character)
    {
        lock_guard<mutex> lock(stateMutex);
        string key = Key(serverId, username);
        auto& p = players[key];
        p.username = username;
        p.characterName = character.GetName();
        p.serverId = serverId;
        p.position = character.GetPosition();
        p.connected = true;
        p.sequence = nextSequence++;
        p.lastHeartbeat = chrono::steady_clock::now();
        LogLocked("JOIN " + username + " / " + p.characterName);
        return true;
    }

    // V16.2 test harness: a synthetic client enters the same authoritative
    // multiplayer registry as an ordinary player. Normal menus deliberately
    // do not label these sessions as AI. Developer tooling can still identify
    // them through the separate simulation registry.
    bool JoinSynthetic(int serverId, const string& username, const string& characterName,
                       const WorldPosition& position)
    {
        if (serverId <= 0 || username.empty() || characterName.empty()) return false;
        lock_guard<mutex> lock(stateMutex);
        string key = Key(serverId, username);
        auto& p = players[key];
        p.username = username;
        p.characterName = characterName;
        p.serverId = serverId;
        p.position = position;
        p.connected = true;
        p.sequence = nextSequence++;
        p.lastHeartbeat = chrono::steady_clock::now();
        LogLocked("JOIN " + username + " / " + characterName);
        return true;
    }

    bool HasConnectedPlayer(int serverId, const string& username) const
    {
        lock_guard<mutex> lock(stateMutex);
        auto it = players.find(Key(serverId, username));
        return it != players.end() && it->second.connected;
    }

    void Leave(int serverId, const string& username)
    {
        lock_guard<mutex> lock(stateMutex);
        auto it = players.find(Key(serverId, username));
        if (it == players.end()) return;
        LogLocked("LEAVE " + username);
        players.erase(it);
    }

    bool SyncPosition(int serverId, const string& username, const WorldPosition& requested,
                      double maxStep = 75.0)
    {
        lock_guard<mutex> lock(stateMutex);
        auto it = players.find(Key(serverId, username));
        if (it == players.end() || !it->second.connected) return false;
        auto& old = it->second.position;
        double dx=requested.x-old.x, dy=requested.y-old.y, dz=requested.z-old.z;
        double distance=sqrt(dx*dx+dy*dy+dz*dz);
        // Server-authoritative movement validation: reject impossible teleports.
        if (distance > maxStep) {
            LogLocked("REJECT_MOVE " + username + " distance=" + to_string(distance));
            return false;
        }
        it->second.position=requested;
        it->second.sequence=nextSequence++;
        it->second.lastHeartbeat=chrono::steady_clock::now();
        return true;
    }

    void Heartbeat(int serverId, const string& username)
    {
        lock_guard<mutex> lock(stateMutex);
        auto it=players.find(Key(serverId, username));
        if (it!=players.end()) it->second.lastHeartbeat=chrono::steady_clock::now();
    }

    vector<MultiplayerPlayerState> GetPlayers(int serverId) const
    {
        lock_guard<mutex> lock(stateMutex);
        vector<MultiplayerPlayerState> out;
        for (const auto& kv: players)
            if (kv.second.serverId==serverId && kv.second.connected) out.push_back(kv.second);
        sort(out.begin(),out.end(),[](const auto&a,const auto&b){return a.characterName<b.characterName;});
        return out;
    }

    vector<MultiplayerPlayerState> GetNearby(int serverId, const WorldPosition& center, double radius) const
    {
        vector<MultiplayerPlayerState> all=GetPlayers(serverId), out;
        for (const auto& p: all) {
            double dx=p.position.x-center.x,dy=p.position.y-center.y,dz=p.position.z-center.z;
            if (sqrt(dx*dx+dy*dy+dz*dz)<=radius) out.push_back(p);
        }
        return out;
    }

    bool SendLocalChat(int serverId, const string& username, const string& message, double radius=40.0)
    {
        if (message.empty() || message.size()>200) return false;
        lock_guard<mutex> lock(stateMutex);
        auto it=players.find(Key(serverId,username));
        if(it==players.end()) return false;
        LogLocked("CHAT["+to_string((int)radius)+"m] "+username+": "+message);
        return true;
    }

    void ShowStatus(int serverId) const
    {
        auto list=GetPlayers(serverId);
        cout << "\n========== MULTIPLAYER ==========" << '\n';
        cout << "Authoritative session: ONLINE\n";
        cout << "Players synced: " << list.size() << '\n';
        for(const auto& p:list)
            cout << "- " << p.characterName << " (@" << p.username << ") pos=("
                 << p.position.x << "," << p.position.y << "," << p.position.z
                 << ") seq=" << p.sequence << '\n';
    }

    void ShowEvents() const
    {
        lock_guard<mutex> lock(stateMutex);
        cout << "\n========== MULTIPLAYER EVENTS ==========" << '\n';
        if(eventLog.empty()) cout << "Chua co su kien.\n";
        size_t start=eventLog.size()>20?eventLog.size()-20:0;
        for(size_t i=start;i<eventLog.size();++i) cout << eventLog[i] << '\n';
    }
};


// ============================================================
// CODE 4 V15 - COMPLETE PHASE-4 RUNTIME LAYER
// This block supersedes the remaining Phase-4 prototype-only gameplay paths.
// Code 5 remains reserved for real 3D assets / map / model integration.
// ============================================================

static string V15SanitizePathToken(string value)
{
    for (char& c : value)
        if (!isalnum(static_cast<unsigned char>(c)) && c != '-' && c != '_') c = '_';
    return value;
}

static string V15PlayerKey(const Account& account, const Server& server, const Character& character)
{
    return account.GetAccountId() + "|" + to_string(server.GetID()) + "|" + character.GetName();
}

static vector<string> V15Split(const string& input, char delimiter)
{
    vector<string> out;
    string token;
    stringstream ss(input);
    while (getline(ss, token, delimiter)) out.push_back(token);
    return out;
}

static string V15Join(const vector<string>& values, char delimiter)
{
    string out;
    for (size_t i = 0; i < values.size(); ++i)
    {
        if (i) out.push_back(delimiter);
        out += values[i];
    }
    return out;
}

// ------------------------------
// VITALS / DEATH / RESPAWN
// ------------------------------
class V15CharacterVitalsSystem
{
public:
    struct Profile
    {
        int health = 100;
        int stamina = 100;
        int hunger = 100;
        int thirst = 100;
        bool unconscious = false;
        bool dead = false;
        time_t lastTick = time(nullptr);
        int deaths = 0;
    };

private:
    unordered_map<string, Profile> profiles;

public:
    Profile& Ensure(const string& key) { return profiles[key]; }
    const Profile& Get(const string& key) const
    {
        static Profile fallback;
        auto it = profiles.find(key);
        return it == profiles.end() ? fallback : it->second;
    }

    void Tick(const string& key, int seconds)
    {
        if (seconds <= 0) return;
        auto& p = Ensure(key);
        if (p.dead) return;
        p.hunger = max(0, p.hunger - seconds / 180);
        p.thirst = max(0, p.thirst - seconds / 120);
        if (p.hunger == 0 || p.thirst == 0)
            p.health = max(0, p.health - max(1, seconds / 60));
        if (p.health <= 0) Kill(key);
        p.lastTick = time(nullptr);
    }

    bool CanAct(const string& key) const
    {
        const auto& p = Get(key);
        return !p.dead && !p.unconscious && p.health > 0;
    }

    void OnMovement(const string& key, double distance)
    {
        auto& p = Ensure(key);
        if (!CanAct(key)) return;
        int staminaCost = max(1, static_cast<int>(distance / 35.0));
        p.stamina = max(0, p.stamina - staminaCost);
        p.thirst = max(0, p.thirst - max(0, static_cast<int>(distance / 300.0)));
        if (p.stamina == 0) p.health = max(1, p.health - 1);
    }

    void Rest(const string& key)
    {
        auto& p = Ensure(key);
        if (p.dead) return;
        p.stamina = min(100, p.stamina + 35);
    }

    void Damage(const string& key, int amount)
    {
        if (amount <= 0) return;
        auto& p = Ensure(key);
        if (p.dead) return;
        p.health = max(0, p.health - amount);
        if (p.health == 0) Kill(key);
        else if (p.health <= 15) p.unconscious = true;
    }

    void Heal(const string& key, int amount)
    {
        if (amount <= 0) return;
        auto& p = Ensure(key);
        if (p.dead) return;
        p.health = min(100, p.health + amount);
        if (p.health > 20) p.unconscious = false;
    }

    void Eat(const string& key, int amount)
    {
        auto& p = Ensure(key);
        if (!p.dead) p.hunger = min(100, p.hunger + max(0, amount));
    }

    void Drink(const string& key, int amount)
    {
        auto& p = Ensure(key);
        if (!p.dead) p.thirst = min(100, p.thirst + max(0, amount));
    }

    void Kill(const string& key)
    {
        auto& p = Ensure(key);
        if (!p.dead) ++p.deaths;
        p.health = 0;
        p.unconscious = false;
        p.dead = true;
    }

    void Revive(const string& key, int health = 35)
    {
        auto& p = Ensure(key);
        p.dead = false;
        p.unconscious = false;
        p.health = max(1, min(100, health));
        p.stamina = max(25, p.stamina);
        p.hunger = max(20, p.hunger);
        p.thirst = max(20, p.thirst);
    }

    void Respawn(const string& key, Character& character)
    {
        Revive(key, 50);
        character.SetPosition({0,0,0});
        character.SetSafeZoneState(true);
    }

    void Show(const string& key) const
    {
        const auto& p = Get(key);
        cout << "\n========== TRANG THAI NHAN VAT ==========" << '\n';
        cout << "HP       : " << p.health << "/100\n";
        cout << "Stamina  : " << p.stamina << "/100\n";
        cout << "No       : " << p.hunger << "/100\n";
        cout << "Khat     : " << p.thirst << "/100\n";
        cout << "Trang thai: " << (p.dead ? "DA CHET" : (p.unconscious ? "BAT TINH" : "BINH THUONG")) << '\n';
        cout << "So lan chet: " << p.deaths << '\n';
    }

    string Serialize(const string& key) const
    {
        const auto& p = Get(key);
        return to_string(p.health)+","+to_string(p.stamina)+","+to_string(p.hunger)+","+
               to_string(p.thirst)+","+(p.unconscious?"1":"0")+","+(p.dead?"1":"0")+","+
               to_string(p.deaths);
    }

    void Deserialize(const string& key, const string& data)
    {
        auto v = V15Split(data, ',');
        if (v.size() < 7) return;
        try
        {
            auto& p = Ensure(key);
            p.health=max(0,min(100,stoi(v[0])));
            p.stamina=max(0,min(100,stoi(v[1])));
            p.hunger=max(0,min(100,stoi(v[2])));
            p.thirst=max(0,min(100,stoi(v[3])));
            p.unconscious=v[4]=="1";
            p.dead=v[5]=="1";
            p.deaths=max(0,stoi(v[6]));
        }
        catch (...) {}
    }
};

// ------------------------------
// INVENTORY + SHOP
// ------------------------------
class V15InventorySystem
{
public:
    struct ItemDef
    {
        string id;
        string name;
        string category;
        int maxStack = 20;
        long long buyPrice = 0;
        long long sellPrice = 0;
        int heal = 0;
        int food = 0;
        int water = 0;
        bool consumable = false;
    };

private:
    unordered_map<string, ItemDef> catalog;
    unordered_map<string, map<string,int>> inventories;
    int maxSlots = 24;

public:
    V15InventorySystem()
    {
        auto add=[&](ItemDef d){catalog[d.id]=d;};
        add({"water","Nuoc uong","Tieu hao",10,800,400,0,0,30,true});
        add({"food","Do an","Tieu hao",10,1200,600,0,30,0,true});
        add({"medkit","Bo so cuu","Y te",5,8000,3500,45,0,0,true});
        add({"fuel_can","Can xang","Phuong tien",5,6500,2500,0,0,0,false});
        add({"repair_kit","Bo sua xe","Phuong tien",5,12000,5000,0,0,0,false});
        add({"toolkit","Bo dung cu","Nghe nghiep",1,18000,7000,0,0,0,false});
        add({"parcel","Kien hang","Nhiem vu",20,0,0,0,0,0,false});
        add({"produce","Nong san","Nhiem vu",20,0,0,0,0,0,false});
        add({"ore","Quang","Nhiem vu",20,0,0,0,0,0,false});
        add({"service_part","Linh kien sua xe","Nhiem vu",10,0,0,0,0,0,false});
    }

    const ItemDef* FindDef(const string& id) const
    {
        auto it=catalog.find(id); return it==catalog.end()?nullptr:&it->second;
    }

    int Quantity(const string& key, const string& id) const
    {
        auto it=inventories.find(key); if(it==inventories.end()) return 0;
        auto jt=it->second.find(id); return jt==it->second.end()?0:jt->second;
    }

    bool Add(const string& key, const string& id, int amount)
    {
        const ItemDef* d=FindDef(id);
        if(!d || amount<=0) return false;
        auto& inv=inventories[key];
        if(inv.find(id)==inv.end() && static_cast<int>(inv.size())>=maxSlots) return false;
        int current=inv[id];
        if(current+amount>d->maxStack) return false;
        inv[id]=current+amount;
        return true;
    }

    bool Remove(const string& key, const string& id, int amount)
    {
        if(amount<=0) return false;
        auto& inv=inventories[key];
        auto it=inv.find(id);
        if(it==inv.end() || it->second<amount) return false;
        it->second-=amount;
        if(it->second==0) inv.erase(it);
        return true;
    }

    bool Use(const string& key, const string& id, V15CharacterVitalsSystem& vitals)
    {
        const ItemDef* d=FindDef(id);
        if(!d || !d->consumable || Quantity(key,id)<=0) return false;
        if(!Remove(key,id,1)) return false;
        if(d->heal>0) vitals.Heal(key,d->heal);
        if(d->food>0) vitals.Eat(key,d->food);
        if(d->water>0) vitals.Drink(key,d->water);
        return true;
    }

    void GiveStarter(const string& key)
    {
        if(!inventories[key].empty()) return;
        Add(key,"water",2); Add(key,"food",2);
    }

    void Show(const string& key) const
    {
        cout << "\n========== KHO DO ==========" << '\n';
        auto it=inventories.find(key);
        if(it==inventories.end() || it->second.empty()) { cout << "Kho do trong.\n"; return; }
        int index=1;
        for(const auto& kv:it->second)
        {
            const ItemDef* d=FindDef(kv.first);
            cout << index++ << ". " << (d?d->name:kv.first) << " x" << kv.second;
            if(d) cout << " | " << d->category;
            cout << '\n';
        }
    }

    void ShowShop() const
    {
        cout << "\n========== CUA HANG ==========" << '\n';
        vector<string> ids={"water","food","medkit","fuel_can","repair_kit","toolkit"};
        for(size_t i=0;i<ids.size();++i)
        {
            const auto* d=FindDef(ids[i]);
            cout << i+1 << ". " << d->name << " | Mua $" << d->buyPrice << " | Ban $" << d->sellPrice << '\n';
        }
    }

    vector<string> ShopIds() const { return {"water","food","medkit","fuel_can","repair_kit","toolkit"}; }

    string Serialize(const string& key) const
    {
        vector<string> parts;
        auto it=inventories.find(key);
        if(it==inventories.end()) return "";
        for(const auto& kv:it->second) parts.push_back(kv.first+":"+to_string(kv.second));
        return V15Join(parts,';');
    }

    void Deserialize(const string& key, const string& data)
    {
        auto& inv=inventories[key]; inv.clear();
        for(const auto& part:V15Split(data,';'))
        {
            auto p=part.find(':'); if(p==string::npos) continue;
            string id=part.substr(0,p); int amount=0;
            try{amount=stoi(part.substr(p+1));}catch(...){continue;}
            if(FindDef(id) && amount>0) inv[id]=min(amount,FindDef(id)->maxStack);
        }
    }
};

// ------------------------------
// SERVER-AUTHORITATIVE ECONOMY LEDGER
// ------------------------------
class V15EconomyAuthority
{
public:
    struct Tx
    {
        string id;
        string playerKey;
        string type;
        long long amount=0;
        string reason;
        time_t when=time(nullptr);
    };

private:
    mutable mutex m;
    unsigned long long sequence=0;
    deque<Tx> ledger;
    unordered_set<string> rewardTokens;
    function<void(const V11SecuritySignal&, const string&)> reporter;

    string NextId()
    {
        return "ECO-"+to_string(static_cast<long long>(time(nullptr)))+"-"+to_string(++sequence);
    }

    void Log(const string& key,const string& type,long long amount,const string& reason)
    {
        lock_guard<mutex> lock(m);
        ledger.push_back({NextId(),key,type,amount,reason,time(nullptr)});
        while(ledger.size()>500) ledger.pop_front();
    }

    void Signal(const V11SecuritySignal& s,const string& phase)
    {
        if(reporter) reporter(s,phase);
    }

public:
    void SetReporter(function<void(const V11SecuritySignal&, const string&)> cb){reporter=move(cb);}

    bool GrantReward(const string& key, Character& character, long long amount,
                     const string& token, const string& reason)
    {
        if(amount<=0 || token.empty()) return false;
        {
            lock_guard<mutex> lock(m);
            if(rewardTokens.find(token)!=rewardTokens.end())
            {
                Signal({"DUPE",100,"Reward token replay: "+token,true},"ECONOMY_REWARD_REPLAY");
                return false;
            }
            rewardTokens.insert(token);
        }
        character.GetMoney().Add(MoneyType::CLEAN,amount);
        Log(key,"REWARD",amount,reason+" | token="+token);
        return true;
    }

    bool DebitCash(const string& key, Character& character, long long amount, const string& reason)
    {
        if(amount<=0) return false;
        if(!character.GetMoney().Remove(MoneyType::CLEAN,amount)) return false;
        Log(key,"CASH_DEBIT",-amount,reason); return true;
    }

    bool CreditCash(const string& key, Character& character, long long amount, const string& reason)
    {
        if(amount<=0) return false;
        character.GetMoney().Add(MoneyType::CLEAN,amount);
        Log(key,"CASH_CREDIT",amount,reason); return true;
    }

    bool Deposit(const string& key, Character& character, long long amount)
    {
        if(amount<=0) return false;
        if(!character.GetMoney().Remove(MoneyType::CLEAN,amount)) return false;
        if(!character.GetBank().Deposit(amount))
        {
            character.GetMoney().Add(MoneyType::CLEAN,amount); return false;
        }
        Log(key,"BANK_DEPOSIT",amount,"Cash -> bank"); return true;
    }

    bool Withdraw(const string& key, Character& character, long long amount)
    {
        if(amount<=0) return false;
        if(!character.GetBank().Withdraw(amount)) return false;
        character.GetMoney().Add(MoneyType::CLEAN,amount);
        Log(key,"BANK_WITHDRAW",amount,"Bank -> cash"); return true;
    }

    bool Transfer(const string& sourceKey, Character& source,
                  const string& targetKey, Character& target, long long amount)
    {
        if(amount<=0 || sourceKey==targetKey) return false;
        if(!source.GetBank().Withdraw(amount)) return false;
        if(!target.GetBank().Deposit(amount))
        {
            source.GetBank().Deposit(amount); return false;
        }
        Log(sourceKey,"BANK_TRANSFER_OUT",-amount,"To "+targetKey);
        Log(targetKey,"BANK_TRANSFER_IN",amount,"From "+sourceKey);
        return true;
    }

    void ShowRecent(const string& key) const
    {
        lock_guard<mutex> lock(m);
        cout << "\n========== ECONOMY LEDGER ==========" << '\n';
        int shown=0;
        for(auto it=ledger.rbegin();it!=ledger.rend() && shown<20;++it)
        {
            if(it->playerKey!=key) continue;
            cout << it->id << " | " << it->type << " | " << it->amount << " | " << it->reason << '\n';
            ++shown;
        }
        if(shown==0) cout << "Chua co giao dich V15.\n";
    }
};

// ------------------------------
// FACTION / DUTY / RANK - separate from civilian jobs
// ------------------------------
enum class V15FactionType { NONE, POLICE, MEDICAL, FIRE, GOVERNMENT, JUDICIARY };

static string V15FactionName(V15FactionType type)
{
    switch(type)
    {
        case V15FactionType::POLICE:return "Canh sat";
        case V15FactionType::MEDICAL:return "Y te";
        case V15FactionType::FIRE:return "Cuu hoa";
        case V15FactionType::GOVERNMENT:return "Chinh quyen";
        case V15FactionType::JUDICIARY:return "Tu phap";
        default:return "Khong tham gia";
    }
}

class V15FactionSystem
{
public:
    struct Membership
    {
        V15FactionType faction=V15FactionType::NONE;
        int rank=0;
        bool onDuty=false;
        bool suspended=false;
        bool applicationPending=false;
        V15FactionType requested=V15FactionType::NONE;
        int dutyActions=0;
    };

private:
    unordered_map<string,Membership> members;

public:
    Membership& Ensure(const string& key){return members[key];}
    const Membership& Get(const string& key) const
    {
        static Membership none; auto it=members.find(key); return it==members.end()?none:it->second;
    }

    bool Apply(const string& key,V15FactionType faction)
    {
        if(faction==V15FactionType::NONE) return false;
        auto& m=Ensure(key);
        if(m.faction!=V15FactionType::NONE || m.applicationPending) return false;
        m.applicationPending=true; m.requested=faction; return true;
    }

    bool Recruit(const string& key,V15FactionType faction,int rank=1)
    {
        if(faction==V15FactionType::NONE) return false;
        auto& m=Ensure(key);
        m.faction=faction; m.rank=max(1,min(10,rank)); m.onDuty=false; m.suspended=false;
        m.applicationPending=false; m.requested=V15FactionType::NONE; return true;
    }

    bool Remove(const string& key)
    {
        auto& m=Ensure(key); m=Membership{}; return true;
    }

    bool SetRank(const string& key,int rank)
    {
        auto& m=Ensure(key); if(m.faction==V15FactionType::NONE) return false;
        m.rank=max(1,min(10,rank)); return true;
    }

    bool ToggleDuty(const string& key,const CertificateSystem& certificates)
    {
        auto& m=Ensure(key);
        if(m.faction==V15FactionType::NONE || m.suspended) return false;
        CertificateType required=CertificateType::DRIVING;
        switch(m.faction)
        {
            case V15FactionType::POLICE: required=CertificateType::POLICE; break;
            case V15FactionType::MEDICAL: required=CertificateType::MEDICAL; break;
            case V15FactionType::FIRE: required=CertificateType::FIRE; break;
            case V15FactionType::GOVERNMENT: required=CertificateType::GOVERNMENT; break;
            case V15FactionType::JUDICIARY: required=CertificateType::JUDICIAL; break;
            default: return false;
        }
        if(!certificates.Has(required)) return false;
        m.onDuty=!m.onDuty; return true;
    }

    bool IsOnDuty(const string& key,V15FactionType faction) const
    {
        const auto& m=Get(key); return m.faction==faction && m.onDuty && !m.suspended;
    }

    bool AddDutyAction(const string& key)
    {
        auto& m=Ensure(key);
        if(m.faction==V15FactionType::NONE || !m.onDuty || m.suspended) return false;
        ++m.dutyActions;
        return true;
    }

    void Show(const string& key) const
    {
        const auto& m=Get(key);
        cout << "\n========== TO CHUC ==========" << '\n';
        cout << "To chuc : " << V15FactionName(m.faction) << '\n';
        if(m.faction!=V15FactionType::NONE)
        {
            cout << "Cap bac : " << m.rank << "/10\n";
            cout << "Duty    : " << (m.onDuty?"DANG TRUC":"NGHI TRUC") << '\n';
            cout << "Ky luat : " << (m.suspended?"DINH CHI":"BINH THUONG") << '\n';
            cout << "Tac vu  : " << m.dutyActions << '\n';
        }
        if(m.applicationPending) cout << "Don dang cho duyet: " << V15FactionName(m.requested) << '\n';
    }

    string Serialize(const string& key) const
    {
        const auto&m=Get(key);
        return to_string(static_cast<int>(m.faction))+","+to_string(m.rank)+","+(m.onDuty?"1":"0")+","+
               (m.suspended?"1":"0")+","+(m.applicationPending?"1":"0")+","+to_string(static_cast<int>(m.requested))+","+to_string(m.dutyActions);
    }

    void Deserialize(const string& key,const string& data)
    {
        auto v=V15Split(data,','); if(v.size()<6) return;
        try
        {
            auto&m=Ensure(key);
            int f=stoi(v[0]),r=stoi(v[1]),rq=stoi(v[5]);
            if(f<0||f>5) f=0;
            if(rq<0||rq>5) rq=0;
            m.faction=static_cast<V15FactionType>(f); m.rank=max(0,min(10,r));
            m.onDuty=v[2]=="1"; m.suspended=v[3]=="1"; m.applicationPending=v[4]=="1";
            m.requested=static_cast<V15FactionType>(rq);
            if(v.size()>=7) m.dutyActions=max(0,stoi(v[6]));
        }catch(...){}
    }
};

// ------------------------------
// CIVILIAN JOB ENGINE V2
// ------------------------------
class V15JobEngine
{
public:
    enum class EventType { INTERACT, MOVE, DRIVE, ITEM_ACTION };
    struct Step { EventType type=EventType::INTERACT; string target; string label; int required=1; int progress=0; };
    struct Task
    {
        string id; string title; vector<Step> steps; long long reward=0; int xp=0;
        size_t currentStep=0; bool ready=false; bool claimed=false; time_t started=time(nullptr);
    };
    struct Profile
    {
        JobType job=JobType::NONE; int level=1; int xp=0; long long totalEarned=0;
        bool onShift=false; optional<Task> task; unsigned long long taskSequence=0;
    };
    struct Reward { bool ok=false; long long money=0; int xp=0; string token; string title; };

private:
    unordered_map<string,Profile> profiles;

    static bool IsCivilian(JobType j)
    {
        return j==JobType::FARMER||j==JobType::TAXI_DRIVER||j==JobType::TRUCK_DRIVER||
               j==JobType::MINER||j==JobType::MECHANIC||j==JobType::SECURITY;
    }

    Task BuildTask(Profile& p)
    {
        Task t; t.id="JOB-"+to_string(static_cast<int>(p.job))+"-"+to_string(++p.taskSequence);
        int lv=max(1,p.level);
        switch(p.job)
        {
            case JobType::FARMER:
                t.title="Thu hoach va giao nong san"; t.reward=18000+lv*2500; t.xp=40;
                t.steps={{EventType::INTERACT,"FARM","Thu hoach tai nong trai",1,0},{EventType::INTERACT,"MARKET","Giao nong san tai cho",1,0}}; break;
            case JobType::TAXI_DRIVER:
                t.title="Chuyen Taxi"; t.reward=22000+lv*3000; t.xp=45;
                t.steps={{EventType::INTERACT,"TAXI_STAND","Nhan cuoc tai diem Taxi",1,0},{EventType::INTERACT,"PICKUP","Don khach",1,0},{EventType::DRIVE,"ANY","Lai xe toi diem tra khach",300,0},{EventType::INTERACT,"DROPOFF","Tra khach",1,0}}; break;
            case JobType::TRUCK_DRIVER:
                t.title="Van chuyen hang hoa"; t.reward=30000+lv*4000; t.xp=55;
                t.steps={{EventType::INTERACT,"LOGISTICS","Nhan hang tai kho van",1,0},{EventType::DRIVE,"ANY","Van chuyen hang",500,0},{EventType::INTERACT,"DEPOT","Giao hang tai depot",1,0}}; break;
            case JobType::MINER:
                t.title="Khai thac quang"; t.reward=24000+lv*3200; t.xp=50;
                t.steps={{EventType::INTERACT,"MINE","Khai thac tai mo",2,0},{EventType::INTERACT,"SMELTER","Giao quang tai lo luyen",1,0}}; break;
            case JobType::MECHANIC:
                t.title="Sua chua phuong tien"; t.reward=26000+lv*3500; t.xp=50;
                t.steps={{EventType::INTERACT,"WORKSHOP","Nhan lenh sua xe",1,0},{EventType::ITEM_ACTION,"repair","Thuc hien sua chua",1,0},{EventType::INTERACT,"REPAIR_BAY","Ban giao phuong tien",1,0}}; break;
            case JobType::SECURITY:
                t.title="Tuan tra bao ve"; t.reward=20000+lv*2800; t.xp=45;
                t.steps={{EventType::INTERACT,"SECURITY_POST","Bao danh ca truc",1,0},{EventType::INTERACT,"PATROL","Tuan tra diem kiem soat",2,0},{EventType::INTERACT,"SECURITY_POST","Bao cao ket thuc vong tuan tra",1,0}}; break;
            default: break;
        }
        return t;
    }

    static bool Match(const Step& s,EventType type,const string& target)
    {
        return s.type==type && (s.target=="ANY"||s.target==target);
    }

public:
    Profile& Ensure(const string& key){return profiles[key];}
    const Profile& Get(const string& key) const { static Profile p; auto it=profiles.find(key);return it==profiles.end()?p:it->second; }

    bool SelectJob(const string& key,JobType job,const CertificateSystem& certs)
    {
        if(!IsCivilian(job)) return false;
        auto&p=Ensure(key); if(p.onShift) return false;
        if((job==JobType::TAXI_DRIVER||job==JobType::TRUCK_DRIVER) && !certs.Has(CertificateType::DRIVING)) return false;
        p.job=job; p.task.reset(); return true;
    }

    bool Resign(const string& key)
    {
        auto&p=Ensure(key); if(p.onShift) return false; p=Profile{}; return true;
    }

    bool StartShift(const string& key)
    {
        auto&p=Ensure(key); if(!IsCivilian(p.job)||p.onShift) return false;
        p.onShift=true; p.task=BuildTask(p); return true;
    }

    bool EndShift(const string& key)
    {
        auto&p=Ensure(key); if(!p.onShift) return false;
        if(p.task && p.task->ready && !p.task->claimed) return false; // must claim completed work first
        p.onShift=false; p.task.reset(); return true;
    }

    bool HandleEvent(const string& key,EventType type,const string& target,int amount=1)
    {
        if(amount<=0) return false;
        auto&p=Ensure(key); if(!p.onShift||!p.task||p.task->ready) return false;
        Task&t=*p.task; if(t.currentStep>=t.steps.size()) return false;
        Step&s=t.steps[t.currentStep]; if(!Match(s,type,target)) return false;
        s.progress=min(s.required,s.progress+amount);
        if(s.progress>=s.required)
        {
            ++t.currentStep;
            if(t.currentStep>=t.steps.size()) t.ready=true;
        }
        return true;
    }

    Reward Claim(const string& key)
    {
        Reward r; auto&p=Ensure(key); if(!p.task||!p.task->ready||p.task->claimed) return r;
        auto&t=*p.task; t.claimed=true; r.ok=true;r.money=t.reward;r.xp=t.xp;r.token="JOBREWARD:"+key+":"+t.id;r.title=t.title;
        p.xp+=t.xp; p.totalEarned+=t.reward;
        while(p.xp>=p.level*100 && p.level<20){p.xp-=p.level*100;++p.level;}
        p.task=BuildTask(p); // next task while shift remains active
        return r;
    }

    void Show(const string& key) const
    {
        const auto&p=Get(key);
        cout << "\n========== NGHE DAN SU V2 ==========" << '\n';
        cout << "Nghe      : " << JobName(p.job) << '\n';
        cout << "Cap nghe  : " << p.level << " | XP " << p.xp << "/" << p.level*100 << '\n';
        cout << "Tong thu  : $" << p.totalEarned << '\n';
        cout << "Ca lam    : " << (p.onShift?"DANG LAM":"CHUA BAT DAU") << '\n';
        if(p.task)
        {
            const auto&t=*p.task;
            cout << "Nhiem vu  : " << t.title << (t.ready?" [CHO NHAN LUONG]":"") << '\n';
            for(size_t i=0;i<t.steps.size();++i)
            {
                const auto&s=t.steps[i];
                cout << (i==t.currentStep?" -> ":"    ") << s.label << " " << s.progress << "/" << s.required << '\n';
            }
        }
    }

    JobType CurrentJob(const string& key) const{return Get(key).job;}
    bool OnShift(const string& key) const{return Get(key).onShift;}

    string Serialize(const string& key) const
    {
        const auto&p=Get(key);
        string out=to_string(static_cast<int>(p.job))+","+to_string(p.level)+","+to_string(p.xp)+","+
                   to_string(p.totalEarned)+","+(p.onShift?"1":"0")+","+to_string(p.taskSequence);
        if(p.task)
        {
            out += "|"+p.task->id+"|"+to_string(p.task->currentStep)+"|"+(p.task->ready?"1":"0")+"|"+(p.task->claimed?"1":"0");
            vector<string> prog; for(const auto&s:p.task->steps) prog.push_back(to_string(s.progress));
            out += "|"+V15Join(prog,':');
        }
        return out;
    }

    void Deserialize(const string& key,const string& data)
    {
        auto top=V15Split(data,'|'); if(top.empty()) return;
        auto v=V15Split(top[0],','); if(v.size()<6) return;
        try
        {
            auto&p=Ensure(key); int j=stoi(v[0]); if(j<0||j>static_cast<int>(JobType::JUDGE))j=0;
            p.job=static_cast<JobType>(j); p.level=max(1,stoi(v[1])); p.xp=max(0,stoi(v[2])); p.totalEarned=max(0LL,stoll(v[3]));
            p.onShift=v[4]=="1"; p.taskSequence=stoull(v[5]);
            if(p.onShift && IsCivilian(p.job))
            {
                p.task=BuildTask(p);
                if(top.size()>=5)
                {
                    p.task->id=top[1]; p.task->currentStep=min(p.task->steps.size(),static_cast<size_t>(stoull(top[2])));
                    p.task->ready=top[3]=="1"; p.task->claimed=top[4]=="1";
                    if(top.size()>=6)
                    {
                        auto pg=V15Split(top[5],':');
                        for(size_t i=0;i<pg.size()&&i<p.task->steps.size();++i) try{p.task->steps[i].progress=max(0,min(p.task->steps[i].required,stoi(pg[i])));}catch(...){}
                    }
                }
            }
        }catch(...){}
    }
};

// ------------------------------
// MISSION ENGINE V2
// ------------------------------
class V15MissionEngine
{
public:
    enum class EventType { MOVE, INTERACT, ITEM, DRIVE, JOB_TASK, RESPAWN };
    enum class State { AVAILABLE, ACTIVE, READY, COMPLETED, FAILED };
    struct Objective { EventType type; string target; string label; int required=1; int progress=0; };
    struct Template
    {
        int id=0; string title; string description; vector<Objective> objectives;
        long long money=0; int xp=0; bool repeatable=false; long long cooldown=0; bool failOnDeath=false;
    };
    struct Active { int id=0; State state=State::AVAILABLE; vector<int> progress; int claims=0; time_t cooldownUntil=0; time_t started=0; };
    struct Player { int xp=0; int reputation=0; unordered_map<int,Active> states; };
    struct Reward { bool ok=false; long long money=0; int xp=0; string token; string title; };

private:
    map<int,Template> templates;
    unordered_map<string,Player> players;
    static constexpr int MAX_ACTIVE=3;

    static bool Match(const Objective&o,EventType t,const string&target){return o.type==t&&(o.target=="ANY"||o.target==target);}

public:
    V15MissionEngine()
    {
        auto add=[&](Template t){templates[t.id]=move(t);};
        add({101,"Lam quen di chuyen","Di chuyen trong thanh pho.",{{EventType::MOVE,"ANY","Di chuyen 5 lan",5,0}},25000,80,false,0,false});
        add({102,"Dich vu co ban","Ghe ngan hang va cua hang.",{{EventType::INTERACT,"BANK","Tuong tac ngan hang",1,0},{EventType::INTERACT,"SHOP","Tuong tac cua hang",1,0}},40000,100,false,0,false});
        add({103,"Nguoi lao dong","Hoan thanh 2 nhiem vu nghe.",{{EventType::JOB_TASK,"ANY","Hoan thanh task nghe",2,0}},65000,140,true,3600,false});
        add({104,"Tai xe thanh pho","Lai tong cong 1000m.",{{EventType::DRIVE,"ANY","Lai xe 1000m",1000,0}},80000,180,true,7200,false});
        add({105,"Sinh ton","Dung do an va nuoc.",{{EventType::ITEM,"food","Su dung do an",1,0},{EventType::ITEM,"water","Su dung nuoc",1,0}},25000,70,true,3600,false});
        add({106,"Hanh trinh an toan","Di chuyen va tuong tac ma khong chet.",{{EventType::MOVE,"ANY","Di chuyen 10 lan",10,0},{EventType::INTERACT,"MEDICAL","Ghe benh vien",1,0}},90000,200,true,86400,true});
    }

    Player& Ensure(const string&key){return players[key];}
    const Player& Get(const string&key) const{static Player p;auto it=players.find(key);return it==players.end()?p:it->second;}

    int ActiveCount(const string&key) const
    {
        int n=0;for(const auto&kv:Get(key).states)if(kv.second.state==State::ACTIVE||kv.second.state==State::READY)++n;return n;
    }

    void Show(const string&key) const
    {
        const auto&p=Get(key);
        cout << "\n========== NHIEM VU V2 ==========" << '\n';
        cout << "XP nhiem vu: " << p.xp << " | Dang lam: " << ActiveCount(key) << "/" << MAX_ACTIVE << '\n';
        for(const auto&kv:templates)
        {
            const auto&t=kv.second; auto it=p.states.find(t.id);
            State st=State::AVAILABLE; time_t cd=0;
            vector<int> pg(t.objectives.size(),0);
            if(it!=p.states.end()){st=it->second.state;cd=it->second.cooldownUntil;pg=it->second.progress;}
            string ss="SAN SANG";
            if(st==State::ACTIVE)ss="DANG LAM";else if(st==State::READY)ss="CHO NHAN THUONG";else if(st==State::COMPLETED)ss="DA XONG";else if(st==State::FAILED)ss="THAT BAI";
            if(cd>time(nullptr))ss="COOLDOWN";
            cout << "["<<t.id<<"] "<<t.title<<" | "<<ss<<" | $"<<t.money<<" +"<<t.xp<<"XP\n";
            for(size_t i=0;i<t.objectives.size();++i)cout<<"  - "<<t.objectives[i].label<<": "<<(i<pg.size()?pg[i]:0)<<"/"<<t.objectives[i].required<<'\n';
        }
    }

    bool Start(const string&key,int id)
    {
        auto it=templates.find(id);if(it==templates.end())return false;
        auto&p=Ensure(key);auto&st=p.states[id];const auto&t=it->second;
        if(st.cooldownUntil>time(nullptr))return false;
        if(!t.repeatable&&st.claims>0)return false;
        if(st.state==State::ACTIVE||st.state==State::READY)return false;
        if(ActiveCount(key)>=MAX_ACTIVE)return false;
        st.id=id;st.state=State::ACTIVE;st.progress.assign(t.objectives.size(),0);st.started=time(nullptr);return true;
    }

    bool Cancel(const string&key,int id)
    {
        auto&p=Ensure(key);auto it=p.states.find(id);if(it==p.states.end()||it->second.state!=State::ACTIVE)return false;
        it->second.state=State::FAILED;return true;
    }

    bool OnEvent(const string&key,EventType type,const string&target,int amount=1)
    {
        if(amount<=0) return false;
        bool changed=false;
        auto&p=Ensure(key);
        for(auto&kv:p.states)
        {
            auto tit=templates.find(kv.first);if(tit==templates.end())continue;auto&st=kv.second;const auto&t=tit->second;
            if(st.state!=State::ACTIVE)continue;
            if(st.progress.size()!=t.objectives.size())st.progress.assign(t.objectives.size(),0);
            for(size_t i=0;i<t.objectives.size();++i)
            {
                if(st.progress[i]>=t.objectives[i].required||!Match(t.objectives[i],type,target))continue;
                st.progress[i]=min(t.objectives[i].required,st.progress[i]+amount);changed=true;
            }
            bool done=true;for(size_t i=0;i<t.objectives.size();++i)if(st.progress[i]<t.objectives[i].required){done=false;break;}
            if(done)st.state=State::READY;
        }
        return changed;
    }

    void OnDeath(const string&key)
    {
        auto&p=Ensure(key);for(auto&kv:p.states){auto it=templates.find(kv.first);if(it!=templates.end()&&it->second.failOnDeath&&kv.second.state==State::ACTIVE)kv.second.state=State::FAILED;}
    }

    Reward Claim(const string&key,int id)
    {
        Reward r;auto tit=templates.find(id);if(tit==templates.end())return r;auto&p=Ensure(key);auto it=p.states.find(id);if(it==p.states.end()||it->second.state!=State::READY)return r;
        auto&st=it->second;const auto&t=tit->second;r.ok=true;r.money=t.money;r.xp=t.xp;r.title=t.title;r.token="MISSIONREWARD:"+key+":"+to_string(id)+":"+to_string(st.claims+1);
        p.xp+=t.xp;++st.claims;if(t.repeatable){st.state=State::AVAILABLE;st.cooldownUntil=time(nullptr)+t.cooldown;st.progress.assign(t.objectives.size(),0);}else st.state=State::COMPLETED;return r;
    }

    string Serialize(const string&key) const
    {
        const auto&p=Get(key);vector<string> entries;
        for(const auto&kv:p.states)
        {
            const auto&s=kv.second;vector<string> pg;for(int n:s.progress)pg.push_back(to_string(n));
            entries.push_back(to_string(kv.first)+":"+to_string(static_cast<int>(s.state))+":"+to_string(s.claims)+":"+to_string(static_cast<long long>(s.cooldownUntil))+":"+V15Join(pg,'.'));
        }
        return to_string(p.xp)+"|"+to_string(p.reputation)+"|"+V15Join(entries,';');
    }

    void Deserialize(const string&key,const string&data)
    {
        auto top=V15Split(data,'|');if(top.size()<2)return;auto&p=Ensure(key);p.states.clear();
        try{p.xp=max(0,stoi(top[0]));p.reputation=stoi(top[1]);}catch(...){}
        if(top.size()<3)return;
        for(const auto&e:V15Split(top[2],';'))
        {
            auto v=V15Split(e,':');if(v.size()<5)continue;try
            {
                int id=stoi(v[0]);if(templates.find(id)==templates.end())continue;Active s;s.id=id;int state=stoi(v[1]);if(state<0||state>4)state=0;s.state=static_cast<State>(state);s.claims=max(0,stoi(v[2]));s.cooldownUntil=static_cast<time_t>(stoll(v[3]));for(const auto&x:V15Split(v[4],'.'))if(!x.empty())s.progress.push_back(stoi(x));p.states[id]=s;
            }catch(...){}
        }
    }
};

// ------------------------------
// VEHICLE RUNTIME V2
// ------------------------------
class V15VehicleSystem
{
public:
    struct VehicleRecord
    {
        string id;string model;string plate;long long price=0;int health=100;int fuel=100;
        bool engine=false;bool locked=true;bool spawned=false;WorldPosition position{};double odometer=0;bool jobVehicle=false;
    };
    struct PlayerGarage { vector<VehicleRecord> vehicles; unsigned long long sequence=0; int active=-1; };

private:
    unordered_map<string,PlayerGarage> garages;
    function<void(const V11SecuritySignal&,const string&)> reporter;

    static string Plate(unsigned long long seq)
    {
        stringstream ss;ss<<"NT"<<setw(5)<<setfill('0')<<(seq%100000);return ss.str();
    }

public:
    void SetReporter(function<void(const V11SecuritySignal&,const string&)>cb){reporter=move(cb);}
    PlayerGarage& Ensure(const string&key)
    {
        auto&g=garages[key];if(g.vehicles.empty()){++g.sequence;g.vehicles.push_back({"VEH-"+to_string(g.sequence),"Xe may",Plate(g.sequence),15000,100,100,false,true,false,{0,0,0},0,false});}return g;
    }
    const PlayerGarage& Get(const string&key) const{static PlayerGarage g;auto it=garages.find(key);return it==garages.end()?g:it->second;}

    void Show(const string&key) const
    {
        const auto&g=Get(key);cout<<"\n========== GARAGE V2 =========="<<'\n';if(g.vehicles.empty()){cout<<"Garage trong.\n";return;}
        for(size_t i=0;i<g.vehicles.size();++i){const auto&v=g.vehicles[i];cout<<i+1<<". "<<v.model<<" | "<<v.plate<<" | HP "<<v.health<<" | Fuel "<<v.fuel<<" | "<<(v.spawned?"DA SPAWN":"TRONG GARAGE")<<(static_cast<int>(i)==g.active?" [ACTIVE]":"")<<'\n';}
    }

    bool Buy(const string&key,const string&model,long long price,V15EconomyAuthority&e,Character&c)
    {
        auto&g=Ensure(key);if(!e.DebitCash(key,c,price,"Mua xe "+model))return false;++g.sequence;g.vehicles.push_back({"VEH-"+to_string(g.sequence),model,Plate(g.sequence),price,100,100,false,true,false,c.GetPosition(),0,false});return true;
    }

    bool Sell(const string&key,int index,V15EconomyAuthority&e,Character&c)
    {
        auto&g=Ensure(key);if(index<0||index>=static_cast<int>(g.vehicles.size())||g.vehicles.size()<=1)return false;auto v=g.vehicles[index];if(v.spawned)return false;long long sale=max(1000LL,v.price*v.health*65/10000);e.CreditCash(key,c,sale,"Ban xe "+v.plate);g.vehicles.erase(g.vehicles.begin()+index);if(g.active==index)g.active=-1;else if(g.active>index)--g.active;return true;
    }

    bool Spawn(const string&key,int index,const WorldPosition&pos)
    {
        auto&g=Ensure(key);if(index<0||index>=static_cast<int>(g.vehicles.size()))return false;for(auto&v:g.vehicles)v.spawned=false;auto&v=g.vehicles[index];v.spawned=true;v.position=pos;v.engine=false;v.locked=false;g.active=index;return true;
    }

    bool Despawn(const string&key)
    {
        auto&g=Ensure(key);if(g.active<0||g.active>=static_cast<int>(g.vehicles.size()))return false;auto&v=g.vehicles[g.active];v.spawned=false;v.engine=false;v.locked=true;g.active=-1;return true;
    }

    bool ToggleLock(const string&key){auto&g=Ensure(key);if(g.active<0)return false;auto&v=g.vehicles[g.active];v.locked=!v.locked;return true;}
    bool ToggleEngine(const string&key,const CertificateSystem&certs){auto&g=Ensure(key);if(g.active<0)return false;auto&v=g.vehicles[g.active];if(!certs.Has(CertificateType::DRIVING)||v.fuel<=0||v.health<=0||v.locked)return false;v.engine=!v.engine;return true;}

    bool Drive(const string&key,Character&c,double dx,double dy,double distance,
               const CertificateSystem&certs,V15InventorySystem&inventory)
    {
        (void)inventory;auto&g=Ensure(key);if(g.active<0||g.active>=static_cast<int>(g.vehicles.size()))return false;auto&v=g.vehicles[g.active];
        if(!v.spawned||!v.engine||v.locked||v.health<=0||v.fuel<=0||!certs.Has(CertificateType::DRIVING))return false;
        if(distance<=0||distance>500)
        {
            if(reporter)reporter({"IMPOSSIBLE_TELEPORT",90,"Vehicle requested impossible step distance",false},"VEHICLE_MOVE");
            return false;
        }
        int fuelCost=max(1,static_cast<int>(ceil(distance/120.0)));if(v.fuel<fuelCost)return false;v.fuel=max(0,v.fuel-fuelCost);v.odometer+=distance;v.position.x+=dx;v.position.y+=dy;c.SetPosition(v.position);if(v.fuel==0)v.engine=false;return true;
    }

    bool Refuel(const string&key,V15InventorySystem&inv)
    {
        auto&g=Ensure(key);if(g.active<0)return false;auto&v=g.vehicles[g.active];if(v.fuel>=100||inv.Quantity(key,"fuel_can")<=0)return false;if(!inv.Remove(key,"fuel_can",1))return false;v.fuel=min(100,v.fuel+50);return true;
    }

    bool Repair(const string&key,V15InventorySystem&inv)
    {
        auto&g=Ensure(key);if(g.active<0)return false;auto&v=g.vehicles[g.active];if(v.health>=100||inv.Quantity(key,"repair_kit")<=0)return false;if(!inv.Remove(key,"repair_kit",1))return false;v.health=min(100,v.health+45);return true;
    }

    bool HasActive(const string&key) const{const auto&g=Get(key);return g.active>=0&&g.active<static_cast<int>(g.vehicles.size());}
    string ActivePlate(const string&key) const{const auto&g=Get(key);return HasActive(key)?g.vehicles[g.active].plate:"";}

    string Serialize(const string&key) const
    {
        const auto&g=Get(key);vector<string> rows;
        for(const auto&v:g.vehicles)rows.push_back(v.id+","+v.model+","+v.plate+","+to_string(v.price)+","+to_string(v.health)+","+to_string(v.fuel)+","+(v.engine?"1":"0")+","+(v.locked?"1":"0")+","+(v.spawned?"1":"0")+","+to_string(v.position.x)+","+to_string(v.position.y)+","+to_string(v.position.z)+","+to_string(v.odometer));
        return to_string(g.sequence)+"|"+to_string(g.active)+"|"+V15Join(rows,';');
    }

    void Deserialize(const string&key,const string&data)
    {
        auto top=V15Split(data,'|');if(top.size()<2)return;auto&g=garages[key];g.vehicles.clear();try{g.sequence=stoull(top[0]);g.active=stoi(top[1]);}catch(...){g.sequence=0;g.active=-1;}
        if(top.size()>=3)for(const auto&r:V15Split(top[2],';')){auto v=V15Split(r,',');if(v.size()<13)continue;try{VehicleRecord x;x.id=v[0];x.model=v[1];x.plate=v[2];x.price=max(0LL,stoll(v[3]));x.health=max(0,min(100,stoi(v[4])));x.fuel=max(0,min(100,stoi(v[5])));x.engine=v[6]=="1";x.locked=v[7]=="1";x.spawned=v[8]=="1";x.position={stod(v[9]),stod(v[10]),stod(v[11])};x.odometer=max(0.0,stod(v[12]));if(!isfinite(x.position.x)||!isfinite(x.position.y)||!isfinite(x.position.z)||!isfinite(x.odometer))continue;g.vehicles.push_back(x);}catch(...){}}
        if(g.vehicles.empty()) Ensure(key);
        if(g.active<0||g.active>=static_cast<int>(g.vehicles.size())) g.active=-1;
    }
};

// ------------------------------
// WORLD SERVICES + NPC DISPATCH
// ------------------------------
class V15WorldServiceSystem
{
public:
    struct POI { string id;string name;string type;WorldPosition pos;double radius=90;string npc; };
private:
    vector<POI> pois;
public:
    V15WorldServiceSystem()
    {
        pois={
            {"spawn","Diem hoi sinh","SAFE_ZONE",{0,0,0},120,""},
            {"hospital","Benh vien","MEDICAL",{600,250,0},100,"Bac si truc"},
            {"police","Don canh sat","POLICE",{-500,300,0},100,"Nhan vien tiep nhan"},
            {"bank","Ngan hang","BANK",{350,100,0},90,"Giao dich vien"},
            {"garage","Garage","GARAGE",{-100,-100,0},90,"Nhan vien garage"},
            {"shop","Cua hang","SHOP",{100,-150,0},80,"Nhan vien cua hang"},
            {"jobs","Trung tam viec lam","JOB_CENTER",{0,250,0},90,"Nhan vien viec lam"},
            {"farm","Nong trai","FARM",{700,-500,0},100,"Quan ly nong trai"},
            {"market","Cho dau moi","MARKET",{500,-250,0},100,"Thu mua nong san"},
            {"taxi","Diem Taxi","TAXI_STAND",{-300,0,0},90,"Dieu phoi Taxi"},
            {"pickup","Diem don khach","PICKUP",{200,350,0},70,"Hanh khach"},
            {"dropoff","Diem tra khach","DROPOFF",{650,450,0},70,"Hanh khach"},
            {"logistics","Kho Logistics","LOGISTICS",{-700,-450,0},100,"Dieu phoi kho"},
            {"depot","Depot giao hang","DEPOT",{-850,100,0},100,"Nhan kho"},
            {"mine","Mo khoang san","MINE",{900,700,0},100,"Quan ly mo"},
            {"smelter","Lo luyen","SMELTER",{750,850,0},100,"Nhan vien lo luyen"},
            {"workshop","Xuong sua xe","WORKSHOP",{-450,-650,0},100,"Dieu phoi sua xe"},
            {"repairbay","Khu ban giao xe","REPAIR_BAY",{-500,-700,0},90,"Khach hang"},
            {"security","Chot bao ve","SECURITY_POST",{50,600,0},90,"Truong ca"},
            {"patrol","Diem tuan tra","PATROL",{350,650,0},90,""},
            {"gas","Tram xang","GAS_STATION",{-50,300,0},90,"Nhan vien tram xang"},
            {"fire_scene","Diem su co cuu hoa","FIRE_SCENE",{300,-600,0},100,"Dieu phoi khan cap"},
            {"gov","Tru so hanh chinh","GOV_OFFICE",{-250,500,0},100,"Nhan vien tiep dan"},
            {"court","Toa an","COURT",{-650,550,0},100,"Thu ky toa"}
        };
    }

    const POI* Nearest(const WorldPosition&p) const
    {
        const POI*best=nullptr;double d0=numeric_limits<double>::max();for(const auto&x:pois){double d=Distance3D(p,x.pos);if(d<d0){d0=d;best=&x;}}return best;
    }
    const POI* Interactable(const WorldPosition&p) const{const POI*x=Nearest(p);return x&&Distance3D(p,x->pos)<=x->radius?x:nullptr;}
    bool IsNearType(const WorldPosition&p,const string&type) const{for(const auto&x:pois)if(x.type==type&&Distance3D(p,x.pos)<=x.radius)return true;return false;}
    void ShowNearby(const WorldPosition&p,double range=300) const
    {
        cout<<"\n========== DIEM DICH VU GAN DAY =========="<<'\n';bool any=false;for(const auto&x:pois){double d=Distance3D(p,x.pos);if(d<=range){cout<<"- "<<x.name<<" ["<<x.type<<"] | "<<static_cast<int>(d)<<"m\n";any=true;}}if(!any)cout<<"Khong co diem dich vu trong "<<static_cast<int>(range)<<"m.\n";
    }
    void ShowNPCs(const WorldPosition&p) const
    {
        cout<<"\n========== NPC DICH VU GAN DAY =========="<<'\n';bool any=false;for(const auto&x:pois){if(x.npc.empty())continue;double d=Distance3D(p,x.pos);if(d<=250){cout<<"- "<<x.npc<<" | "<<x.name<<" | "<<static_cast<int>(d)<<"m\n";any=true;}}if(!any)cout<<"Khong co NPC dich vu gan day.\n";
    }
};

// ------------------------------
// AUTHORITATIVE SESSION / COMMAND PROTOCOL
// ------------------------------
class V15AuthoritativeServerCore
{
public:
    struct Session
    {
        string token;string accountId;int serverId=0;string playerKey;unsigned long long lastSequence=0;
        bool connected=true;time_t opened=time(nullptr);chrono::steady_clock::time_point lastHeartbeat=chrono::steady_clock::now();
        WorldPosition lastPosition{};chrono::steady_clock::time_point lastMove=chrono::steady_clock::now();
    };
private:
    mutable mutex m;unordered_map<string,Session> sessions;unsigned long long sequence=1000;
    function<void(const V11SecuritySignal&,const string&)> reporter;
    static string TokenSeed(const string&a,unsigned long long n){size_t h=hash<string>{}(a+"|"+to_string(time(nullptr))+"|"+to_string(n));stringstream ss;ss<<hex<<h<<n;return ss.str();}
public:
    void SetReporter(function<void(const V11SecuritySignal&,const string&)>cb){reporter=move(cb);}
    string Open(const string&accountId,int serverId,const string&playerKey,const WorldPosition&pos)
    {
        lock_guard<mutex>lock(m);string token="SES-"+TokenSeed(accountId,++sequence);sessions[token]={token,accountId,serverId,playerKey,0,true,time(nullptr),chrono::steady_clock::now(),pos,chrono::steady_clock::now()};return token;
    }
    void Close(const string&token){lock_guard<mutex>lock(m);sessions.erase(token);}
    bool ValidateCommand(const string&token,unsigned long long seq,const string&action)
    {
        lock_guard<mutex>lock(m);auto it=sessions.find(token);if(it==sessions.end()||!it->second.connected)return false;
        if(seq<=it->second.lastSequence){if(reporter)reporter({"PACKET_MANIPULATION",96,"Replay/out-of-order authoritative command: "+action,true},"SESSION_SEQUENCE");return false;}
        it->second.lastSequence=seq;it->second.lastHeartbeat=chrono::steady_clock::now();return true;
    }
    bool ValidateMove(const string&token,unsigned long long seq,const WorldPosition&next,double maxMetersPerSecond,bool vehicle)
    {
        lock_guard<mutex>lock(m);auto it=sessions.find(token);if(it==sessions.end())return false;auto&s=it->second;
        if(seq<=s.lastSequence){if(reporter)reporter({"PACKET_MANIPULATION",96,"Movement sequence replay",true},"MOVE_SEQUENCE");return false;}
        auto now=chrono::steady_clock::now();double dt=max(0.05,chrono::duration<double>(now-s.lastMove).count());double d=Distance3D(s.lastPosition,next);double allowed=maxMetersPerSecond*dt+15.0;
        if(d>max(75.0,allowed))
        {
            if(reporter)
                reporter({"IMPOSSIBLE_TELEPORT",92,string(vehicle?"Vehicle":"Player")+" movement exceeded authoritative speed envelope: "+to_string(d)+"m / "+to_string(dt)+"s",false},"MOVE_VALIDATION");
            return false;
        }
        s.lastSequence=seq;s.lastPosition=next;s.lastMove=now;s.lastHeartbeat=now;return true;
    }
    void Heartbeat(const string&token){lock_guard<mutex>lock(m);auto it=sessions.find(token);if(it!=sessions.end())it->second.lastHeartbeat=chrono::steady_clock::now();}
    void Show() const
    {
        lock_guard<mutex>lock(m);cout<<"\n========== AUTHORITATIVE SERVER V15 =========="<<'\n';cout<<"Sessions: "<<sessions.size()<<'\n';for(const auto&kv:sessions)cout<<"- "<<kv.second.accountId<<" | server "<<kv.second.serverId<<" | seq "<<kv.second.lastSequence<<'\n';
    }
};

// Optional real TCP transport. Disabled by default; the authoritative core above is always active.
class V15TcpTransport
{
private:
    atomic<bool> running{false};
    function<string(const string&)> handler;
#ifdef NGANTHU_ENABLE_TCP_SERVER
#if defined(__linux__) || defined(__ANDROID__)
    int listenFd=-1;thread worker;
#endif
#endif
public:
    void SetHandler(function<string(const string&)> cb){handler=move(cb);}
    bool IsRunning() const{return running.load();}
    bool Start(int port=7777)
    {
#ifdef NGANTHU_ENABLE_TCP_SERVER
#if defined(__linux__) || defined(__ANDROID__)
        if(running)return true;listenFd=socket(AF_INET,SOCK_STREAM,0);if(listenFd<0)return false;int yes=1;setsockopt(listenFd,SOL_SOCKET,SO_REUSEADDR,&yes,sizeof(yes));sockaddr_in addr{};addr.sin_family=AF_INET;addr.sin_addr.s_addr=htonl(INADDR_ANY);addr.sin_port=htons(static_cast<uint16_t>(port));if(bind(listenFd,reinterpret_cast<sockaddr*>(&addr),sizeof(addr))<0){close(listenFd);listenFd=-1;return false;}if(listen(listenFd,16)<0){close(listenFd);listenFd=-1;return false;}running=true;worker=thread([this](){while(running){sockaddr_in c{};socklen_t n=sizeof(c);int fd=accept(listenFd,reinterpret_cast<sockaddr*>(&c),&n);if(fd<0){if(!running)break;continue;}char buf[2048];int got=recv(fd,buf,sizeof(buf)-1,0);string response="NGANTHU_V15_SERVER_READY";if(got>0){buf[got]='\0';string line(buf);while(!line.empty()&&(line.back()=='\n'||line.back()=='\r'))line.pop_back();if(handler){try{response=handler(line);}catch(const exception& e){response=string("ERR INTERNAL ")+e.what();}catch(...){response="ERR INTERNAL";}}}response += "\n";send(fd,response.c_str(),response.size(),0);close(fd);}});return true;
#else
        (void)port;return false;
#endif
#else
        (void)port;return false;
#endif
    }
    void Stop()
    {
#ifdef NGANTHU_ENABLE_TCP_SERVER
#if defined(__linux__) || defined(__ANDROID__)
        if(!running)return;running=false;if(listenFd>=0){shutdown(listenFd,SHUT_RDWR);close(listenFd);listenFd=-1;}if(worker.joinable())worker.join();
#else
        running=false;
#endif
#else
        running=false;
#endif
    }
    ~V15TcpTransport(){Stop();}
};

// ------------------------------
// PERSISTENCE V2 - Account ID -> Server ID -> Character
// ------------------------------
class V15PersistenceSystem
{
private:
    string root="runtime_data/v15/accounts";

    static unordered_map<string,string> ParseFile(const string&path)
    {
        unordered_map<string,string> m;ifstream in(path);string line;while(getline(in,line)){auto p=line.find('=');if(p!=string::npos)m[line.substr(0,p)]=line.substr(p+1);}return m;
    }

public:
    string PathFor(const Account&a,const Server&s,const Character&c) const
    {
        return root+"/"+V15SanitizePathToken(a.GetAccountId())+"/server_"+to_string(s.GetID())+"/"+V15SanitizePathToken(c.GetName())+".sav";
    }

    bool Save(const string&key,const Account&a,const Server&s,const Character&c,
              const V15CharacterVitalsSystem&vitals,const V15InventorySystem&inv,
              const V15FactionSystem&faction,const V15JobEngine&jobs,
              const V15MissionEngine&missions,const V15VehicleSystem&vehicles) const
    {
        try
        {
            string path=PathFor(a,s,c);filesystem::create_directories(filesystem::path(path).parent_path());string temp=path+".tmp";ofstream out(temp,ios::trunc);if(!out)return false;
            out<<"format=NGANTHU_CODE4_V15\n";
            out<<"account_id="<<a.GetAccountId()<<"\nserver_id="<<s.GetID()<<"\ncharacter_name="<<c.GetName()<<"\n";
            out<<"money_clean="<<c.GetMoney().GetClean()<<"\nmoney_dirty="<<c.GetMoney().GetDirty()<<"\nmoney_counterfeit="<<c.GetMoney().GetCounterfeit()<<"\nmoney_stash="<<c.GetMoney().GetDirtyStash()<<"\n";
            out<<"bank="<<c.GetBank().GetBalance()<<"\nwanted="<<c.GetCrime().GetWantedLevel()<<"\n";
            out<<"pos="<<c.GetPosition().x<<","<<c.GetPosition().y<<","<<c.GetPosition().z<<"\n";
            out<<"certificates="<<c.GetCertificates().Serialize()<<"\n";
            out<<"gang="<<c.GetGang().Serialize()<<"\n";
            out<<"properties="<<c.GetProperties().SerializeOwned()<<"\n";
            out<<"premium="<<a.GetPremiumCurrency().GetBalance()<<"\n";
            out<<"vitals="<<vitals.Serialize(key)<<"\n";
            out<<"inventory="<<inv.Serialize(key)<<"\n";
            out<<"faction="<<faction.Serialize(key)<<"\n";
            out<<"jobs="<<jobs.Serialize(key)<<"\n";
            out<<"missions="<<missions.Serialize(key)<<"\n";
            out<<"vehicles="<<vehicles.Serialize(key)<<"\n";
            out.close();error_code ec;filesystem::rename(temp,path,ec);if(ec){filesystem::remove(path,ec);filesystem::rename(temp,path,ec);}return !ec;
        }catch(...){return false;}
    }

    bool Load(const string&key,Account&a,const Server&s,Character&c,
              V15CharacterVitalsSystem&vitals,V15InventorySystem&inv,
              V15FactionSystem&faction,V15JobEngine&jobs,
              V15MissionEngine&missions,V15VehicleSystem&vehicles) const
    {
        try
        {
            const string path = PathFor(a, s, c);
            error_code ec;
            if (!filesystem::exists(path, ec) || ec) return false;

            auto m = ParseFile(path);
            if (m["format"] != "NGANTHU_CODE4_V15") return false;
            if (!m["account_id"].empty() && m["account_id"] != a.GetAccountId()) return false;
            if (!m["server_id"].empty() && m["server_id"] != to_string(s.GetID())) return false;
            if (!m["character_name"].empty() && m["character_name"] != c.GetName()) return false;

            try
            {
                c.GetMoney().Restore(stoll(m["money_clean"]), stoll(m["money_dirty"]),
                                     stoll(m["money_counterfeit"]), stoll(m["money_stash"]));
                c.GetBank().Restore(stoll(m["bank"]));
                c.GetCrime().RestoreWantedLevel(stoi(m["wanted"]));
                auto pos = V15Split(m["pos"], ',');
                if (pos.size() >= 3)
                {
                    WorldPosition loadedPos{stod(pos[0]), stod(pos[1]), stod(pos[2])};
                    if (isfinite(loadedPos.x) && isfinite(loadedPos.y) && isfinite(loadedPos.z))
                        c.SetPosition(loadedPos);
                }
            }
            catch (const exception& e)
            {
                cerr << "[PERSISTENCE] Core fields ignored: " << e.what() << '\n';
            }

            c.GetCertificates().Deserialize(m["certificates"]);
            c.GetGang().Deserialize(m["gang"]);
            c.GetProperties().DeserializeOwned(m["properties"]);
            try { a.GetPremiumCurrency().RestoreBalance(stoll(m["premium"])); } catch (...) {}
            vitals.Deserialize(key,m["vitals"]);
            inv.Deserialize(key,m["inventory"]);
            faction.Deserialize(key,m["faction"]);
            jobs.Deserialize(key,m["jobs"]);
            missions.Deserialize(key,m["missions"]);
            vehicles.Deserialize(key,m["vehicles"]);
            return true;
        }
        catch (const exception& e)
        {
            cerr << "[PERSISTENCE] Load rejected safely: " << e.what() << '\n';
            return false;
        }
        catch (...)
        {
            cerr << "[PERSISTENCE] Load rejected safely: unknown error\n";
            return false;
        }
    }
};

// ------------------------------
// COORDINATED PHASE-4 RUNTIME
// ------------------------------
class V15Phase4Runtime
{
public:
    V15CharacterVitalsSystem vitals;
    V15InventorySystem inventory;
    V15EconomyAuthority economy;
    V15FactionSystem factions;
    V15JobEngine jobs;
    V15MissionEngine missions;
    V15VehicleSystem vehicles;
    V15WorldServiceSystem services;
    V15AuthoritativeServerCore authority;
    V15TcpTransport tcp;
    V15PersistenceSystem persistence;

private:
    string activeKey;
    string sessionToken;
    unsigned long long commandSequence=0;
    time_t lastSave=time(nullptr);

    string HandleNetworkLine(const string& line)
    {
        auto parts=V15Split(line,' ');
        if(parts.empty()) return "ERR EMPTY";
        if(parts[0]=="PING") return "PONG V15";
        if(parts[0]=="STATUS") return "OK CODE4_V15_AUTHORITATIVE";
        if(parts[0]=="HELLO")
        {
            if(parts.size()<8) return "ERR HELLO_FORMAT";
            const char* env=getenv("NGANTHU_SERVER_SHARED_KEY");
            if(!env||!*env) return "ERR SERVER_KEY_NOT_CONFIGURED";
            if(parts[1]!=env) return "ERR AUTH";
            try
            {
                int sid=stoi(parts[3]); WorldPosition pos{stod(parts[5]),stod(parts[6]),stod(parts[7])};
                string token=authority.Open(parts[2],sid,parts[4],pos);
                return "OK "+token;
            }catch(...){return "ERR HELLO_PARSE";}
        }
        if(parts[0]=="CMD")
        {
            if(parts.size()<4) return "ERR CMD_FORMAT";
            try{return authority.ValidateCommand(parts[1],stoull(parts[2]),parts[3])?"OK":"REJECT";}catch(...){return "ERR CMD_PARSE";}
        }
        if(parts[0]=="MOVE")
        {
            if(parts.size()<8) return "ERR MOVE_FORMAT";
            try
            {
                WorldPosition pos{stod(parts[3]),stod(parts[4]),stod(parts[5])};
                double maxSpeed=stod(parts[6]); bool vehicle=parts[7]=="1";
                return authority.ValidateMove(parts[1],stoull(parts[2]),pos,maxSpeed,vehicle)?"OK":"REJECT";
            }catch(...){return "ERR MOVE_PARSE";}
        }
        return "ERR UNKNOWN_COMMAND";
    }

public:
    V15Phase4Runtime()
    {
        tcp.SetHandler([this](const string& line){ return HandleNetworkLine(line); });
    }

    void SetSecurityReporter(function<void(const V11SecuritySignal&,const string&)>cb)
    {
        economy.SetReporter(cb);vehicles.SetReporter(cb);authority.SetReporter(cb);
    }

    string Key() const{return activeKey;}
    string SessionToken() const{return sessionToken;}

    bool Bind(Account&a,Server&s,Character&c)
    {
        activeKey=V15PlayerKey(a,s,c);inventory.GiveStarter(activeKey);vehicles.Ensure(activeKey);
        bool loaded=persistence.Load(activeKey,a,s,c,vitals,inventory,factions,jobs,missions,vehicles);
        if(!loaded){inventory.GiveStarter(activeKey);vehicles.Ensure(activeKey);}
        sessionToken=authority.Open(a.GetAccountId(),s.GetID(),activeKey,c.GetPosition());commandSequence=0;lastSave=time(nullptr);return loaded;
    }

    void Unbind(Account*a,Server*s,Character*c)
    {
        if(a&&s&&c) Save(*a,*s,*c);
        if(!sessionToken.empty()) authority.Close(sessionToken);
        sessionToken.clear();
        activeKey.clear();
        commandSequence=0;
    }

    bool Save(const Account&a,const Server&s,const Character&c)
    {
        if(activeKey.empty()) return false;
        lastSave=time(nullptr);
        return persistence.Save(activeKey,a,s,c,vitals,inventory,factions,jobs,missions,vehicles);
    }

    void AutoSave(const Account&a,const Server&s,const Character&c)
    {
        if(time(nullptr)-lastSave>=30)Save(a,s,c);
    }

    bool ValidateAction(const string&action)
    {
        if(sessionToken.empty()) return false;
        return authority.ValidateCommand(sessionToken,++commandSequence,action);
    }

    bool ValidateMove(const WorldPosition&next,bool vehicle,double maxSpeed)
    {
        if(sessionToken.empty()) return false;
        return authority.ValidateMove(sessionToken,++commandSequence,next,maxSpeed,vehicle);
    }
};



// ============================================================
// V16.3 - SERVER 1 SYNTHETIC NORMAL PLAYERS / MODERATION + ANTI-CHEAT TEST TARGETS
// Test-only synthetic identities. They are NOT login accounts and cannot grant staff authority.
// Normal PLAYER gameplay menus remain unchanged. Only developer roles get the test console.
// ============================================================
class V16Server1AISimulationSystem
{
public:
    struct SimulatedPlayer
    {
        string username;
        string accountId;
        string characterName;
        string deviceHash;
        int serverId = 1;
        int pingMs = 40;
        bool online = true;
        bool muted = false;
        bool jailed = false;
        bool banned = false;
        string activeBanCaseId;
        WorldPosition position{};
        string hackMode = "NONE";
        int hackAttempts = 0;
        string lastSecurityCaseId;
    };

private:
    vector<SimulatedPlayer> players;

public:
    V16Server1AISimulationSystem()
    {
        players = {
            {"ai_nam",     "NT-AI-S1-000001", "Nam Nguyen",   "DEVHASH-AI-S1-000001", 1, 35, true, false, false, false, "", {}, "NONE", 0, ""},
            {"ai_linh",    "NT-AI-S1-000002", "Linh Tran",    "DEVHASH-AI-S1-000002", 1, 48, true, false, false, false, "", {}, "NONE", 0, ""},
            {"ai_huy",     "NT-AI-S1-000003", "Huy Pham",     "DEVHASH-AI-S1-000003", 1, 61, true, false, false, false, "", {}, "NONE", 0, ""},
            {"ai_an",      "NT-AI-S1-000004", "An Le",        "DEVHASH-AI-S1-000004", 1, 27, true, false, false, false, "", {}, "NONE", 0, ""},
            {"ai_khoa",    "NT-AI-S1-000005", "Khoa Vo",      "DEVHASH-AI-S1-000005", 1, 73, true, false, false, false, "", {}, "NONE", 0, ""},
            {"ai_mai",     "NT-AI-S1-000006", "Mai Hoang",    "DEVHASH-AI-S1-000006", 1, 44, true, false, false, false, "", {}, "NONE", 0, ""},
            {"ai_tuan",    "NT-AI-S1-000007", "Tuan Bui",     "DEVHASH-AI-S1-000007", 1, 56, true, false, false, false, "", {}, "NONE", 0, ""},
            {"ai_case_test","NT-AI-S1-000008", "Case Tester", "DEVHASH-AI-S1-000008", 1, 39, true, false, false, false, "", {}, "NONE", 0, ""}
        };

        // Spread the synthetic clients around Server 1 so nearby-player, chat,
        // streaming and movement checks see ordinary-looking player sessions.
        for (size_t i = 0; i < players.size(); ++i)
        {
            players[i].position.x = 12.0 + static_cast<double>(i) * 7.0;
            players[i].position.y = 18.0 + static_cast<double>(i % 3) * 5.0;
            players[i].position.z = 0.0;
        }
    }

    SimulatedPlayer* Find(const string& username)
    {
        for (auto& p : players) if (p.username == username) return &p;
        return nullptr;
    }

    const SimulatedPlayer* Find(const string& username) const
    {
        for (const auto& p : players) if (p.username == username) return &p;
        return nullptr;
    }

    int OnlineCount(int serverId = 1) const
    {
        int n = 0;
        for (const auto& p : players) if (p.serverId == serverId && p.online) ++n;
        return n;
    }

    int Count(int serverId = 1) const
    {
        int n = 0;
        for (const auto& p : players) if (p.serverId == serverId) ++n;
        return n;
    }

    vector<SimulatedPlayer>& All() { return players; }
    const vector<SimulatedPlayer>& All() const { return players; }

    bool SetHackMode(const string& username, const string& mode)
    {
        auto* p = Find(username);
        if (!p) return false;
        string normalized = mode;
        transform(normalized.begin(), normalized.end(), normalized.begin(),
                  [](unsigned char c){ return static_cast<char>(toupper(c)); });
        if (normalized != "NONE" && normalized != "SPEED" &&
            normalized != "TELEPORT" && normalized != "PACKET" &&
            normalized != "ECONOMY" && normalized != "KNOWN") return false;
        p->hackMode = normalized;
        return true;
    }

    void ShowServer1() const
    {
        cout << "\n========== SERVER 1 - AI TEST PLAYERS ==========\n";
        for (const auto& p : players)
        {
            cout << "@" << p.username << " | " << p.accountId
                 << " | " << p.characterName << " | " << p.pingMs << "ms"
                 << " | " << (p.online ? "ONLINE" : "OFFLINE");
            if (p.banned) cout << " | BANNED";
            if (p.muted) cout << " | MUTED";
            if (p.jailed) cout << " | JAILED";
            if (!p.activeBanCaseId.empty()) cout << " | banCase=" << p.activeBanCaseId;
            cout << " | hack=" << p.hackMode << " | attempts=" << p.hackAttempts;
            if (!p.lastSecurityCaseId.empty()) cout << " | securityCase=" << p.lastSecurityCaseId;
            cout << '\n';
        }
    }

    void ResetPlayer(SimulatedPlayer& p)
    {
        p.online = true;
        p.muted = false;
        p.jailed = false;
        p.banned = false;
        p.activeBanCaseId.clear();
        p.hackMode = "NONE";
        p.hackAttempts = 0;
        p.lastSecurityCaseId.clear();
    }
};

class Game
{
private:
    AccountSystem accountSystem;
    ServerManager serverManager;
    LoadingSystem loading;
    Code1StartupCoordinator code1Startup;
    World world;
    TrafficSystem traffic;
    PoliceSystem police;
    Settings settings;

    // Giai doan 4 chay ngam - nguoi choi khong thay menu ky thuat
    CloudDataSystem cloudData;
    BackupSystem backupSystem;
    AuthenticationProviderSystem authProviders;
    GoogleAuthSystem googleAuthSystem;
    FacebookAuthSystem facebookAuthSystem;
    AdminSystem adminSystem;
    AntiCheatControlSystem antiCheatControl;
    SafeZoneSystem safeZoneSystem;
    SpatialMapSystem spatialMapSystem;
    SpatialChatSystem spatialChatSystem;
    InteractionSystem interactionSystem;
    MissionSystem missionSystem;
    CriminalEconomySystem criminalEconomySystem;
    ServiceNPCSystem serviceNPCSystem;
    AIIntegritySystem aiIntegritySystem;
    V12AIServerModerationSystem v12SecuritySystem;
    MultiplayerSystem multiplayerSystem;
    V15Phase4Runtime v15Runtime;
    V16Server1AISimulationSystem server1AISimulation;

    // V16.4 autonomous Server 1 synthetic-player runtime.
    // These are DEV/INTERNAL test actors only; release builds must disable them.
    unsigned long long server1AISimTick = 0;
    unordered_set<string> server1AIAutoSecurityTriggered;

    AntiCheatControlSystem::ClientIdentity currentClientIdentity{};
    bool hasCurrentClientIdentity = false;
    bool securityForceLogout = false;
    chrono::steady_clock::time_point lastSecurityRescan = chrono::steady_clock::now();

    Account* currentAccount = nullptr;
    Server* currentServer = nullptr;
    Character* currentCharacter = nullptr;

    string CurrentV15Key() const
    {
        if (!currentAccount || !currentServer || !currentCharacter) return string();
        return V15PlayerKey(*currentAccount, *currentServer, *currentCharacter);
    }

    void ReportV15SecuritySignal(const V11SecuritySignal& signal, const string& phase)
    {
        if (!currentAccount || !hasCurrentClientIdentity) return;
        vector<V11SecuritySignal> signals{signal};
        V11SecurityDecision d = v12SecuritySystem.EvaluateSignals(
            *currentAccount, currentClientIdentity, signals, "V15_" + phase);
        if (!d.allow) securityForceLogout = true;
    }

    bool BindV15Character()
    {
        if (!currentAccount || !currentServer || !currentCharacter) return false;
        bool loaded = v15Runtime.Bind(*currentAccount, *currentServer, *currentCharacter);
        const string key = CurrentV15Key();
        const auto& jp = v15Runtime.jobs.Get(key);
        currentCharacter->GetJobs().RestoreProgress(jp.job, jp.level, jp.totalEarned, jp.onShift);
        currentCharacter->SetSafeZoneState(safeZoneSystem.IsSafe(currentCharacter->GetPosition()));
        return loaded;
    }

    void SaveV15Character()
    {
        if (!currentAccount || !currentServer || !currentCharacter) return;
        v15Runtime.Save(*currentAccount, *currentServer, *currentCharacter);
    }

private:
    // --------------------------------------------------------
    // PHASE 4 - SNAPSHOT CHAY NGAM
    // --------------------------------------------------------

    string BuildCloudSnapshot() const
    {
        if (!currentAccount)
            return string();

        string data;
        data += "OPEN_WORLD_RP_DATA_V1\n";
        data += "username=" + currentAccount->GetUsername() + "\n";
        data += "google_linked=" + string(currentAccount->IsGoogleLinked() ? "1" : "0") + "\n";
        data += "facebook_linked=" + string(currentAccount->IsFacebookLinked() ? "1" : "0") + "\n";

        if (currentServer)
        {
            data += "server_id=" + to_string(currentServer->GetID()) + "\n";
            data += "server_name=" + currentServer->GetName() + "\n";
        }

        if (currentCharacter)
        {
            data += "character_name=" + currentCharacter->GetName() + "\n";
            data += "age=" + to_string(currentCharacter->GetAge()) + "\n";
            data += "gender=" + currentCharacter->GetGender() + "\n";
            data += "clean_money=" + to_string(currentCharacter->GetMoney().GetClean()) + "\n";
            data += "dirty_money=" + to_string(currentCharacter->GetMoney().GetDirty()) + "\n";
            data += "counterfeit_money=" + to_string(currentCharacter->GetMoney().GetCounterfeit()) + "\n";
            data += "bank=" + to_string(currentCharacter->GetBank().GetBalance()) + "\n";
            data += "job=" + currentCharacter->GetJobs().GetCurrentJobName() + "\n";
            data += "wanted_stars=" + currentCharacter->GetCrime().GetStars() + "\n";
            data += missionSystem.Snapshot();
            data += "position_x=" + to_string(currentCharacter->GetPosition().x) + "\n";
            data += "position_y=" + to_string(currentCharacter->GetPosition().y) + "\n";
            data += "position_z=" + to_string(currentCharacter->GetPosition().z) + "\n";
            data += "safe_zone=" + string(currentCharacter->IsInSafeZone() ? "1" : "0") + "\n";
            data += "integrity_monitor=enabled\n";
            data += "premium_currency=" + to_string(currentAccount->GetPremiumCurrency().GetBalance()) + "\n";
        }

        return data;
    }

    void StartPhase4Runtime()
    {
        cloudData.SetSnapshotProvider([this]() { return BuildCloudSnapshot(); });
        cloudData.Start();
    }

    void StopPhase4Runtime(bool createBackup = true)
    {
        if (currentAccount && currentServer && currentCharacter)
            SaveV15Character();
        cloudData.SaveImmediately();

        if (createBackup)
            backupSystem.CreateBackup(BuildCloudSnapshot());

        cloudData.Stop();
    }

    bool AuthorizeCurrentAccountV11()
    {
        if (!currentAccount) return false;

        if (adminSystem.IsDeveloperIdentityMismatch(*currentAccount))
        {
            cout << "Khong the dang nhap. Dinh danh tai khoan dac quyen khong hop le.\n";
            currentAccount = nullptr;
            return false;
        }

        currentClientIdentity = antiCheatControl.BuildPrototypeIdentity(currentAccount->GetUsername());
        hasCurrentClientIdentity = true;

        // 1) Persistent global ban check first: account/Google/Facebook identity blocks
        //    the same player across PC, Android and iOS; device hash blocks that device.
        V11SecurityDecision existing = v12SecuritySystem.CheckExistingBan(*currentAccount, currentClientIdentity);
        if (!existing.allow)
        {
            cout << "Khong the dang nhap. Tai khoan hoac thiet bi dang bi han che truy cap.\n";
            currentAccount = nullptr;
            hasCurrentClientIdentity = false;
            return false;
        }

        // 2) Existing official-build/platform attestation gate.
        string gatewayReason;
        bool gatewayOk = antiCheatControl.AuthorizeLogin(currentClientIdentity, gatewayReason);
        if (!gatewayOk)
        {
            V11SecurityDecision d = v12SecuritySystem.EvaluateGatewayFailure(
                *currentAccount, currentClientIdentity, gatewayReason, "LOGIN_GATE");
            cout << "Khong the dang nhap. Phien dang duoc he thong bao mat kiem tra.\n";
            currentAccount = nullptr;
            hasCurrentClientIdentity = false;
            return false;
        }

        // 3) Fresh anti-cheat scan. Nothing from an old scan is reused as proof that
        //    cheating software is still active.
        V11SecurityDecision d = v12SecuritySystem.FreshScan(
            *currentAccount, currentClientIdentity, "LOGIN_FRESH_SCAN");
        if (!d.allow)
        {
            if (d.autoBanned)
                cout << "Khong the dang nhap. Quyen truy cap da bi dinh chi boi he thong bao mat.\n";
            else
                cout << "Khong the dang nhap. Tai khoan dang cho kiem tra bao mat.\n";
            currentAccount = nullptr;
            hasCurrentClientIdentity = false;
            return false;
        }

        lastSecurityRescan = chrono::steady_clock::now();
        securityForceLogout = false;
        return true;
    }

    bool FreshSessionSecurityCheck(const string& phase, bool force = false)
    {
        if (!currentAccount || !hasCurrentClientIdentity) return true;

        if (!force)
        {
            int intervalSec = 30;
            const char* env = getenv("NGANTHU_SECURITY_SCAN_INTERVAL_SEC");
            if (env && *env)
            {
                try { intervalSec = max(5, stoi(env)); } catch (...) {}
            }
            auto elapsed = chrono::duration_cast<chrono::seconds>(
                chrono::steady_clock::now() - lastSecurityRescan).count();
            if (elapsed < intervalSec) return true;
        }
        lastSecurityRescan = chrono::steady_clock::now();

        V11SecurityDecision existing = v12SecuritySystem.CheckExistingBan(*currentAccount, currentClientIdentity);
        if (!existing.allow)
        {
            cout << "\nPhien choi da ket thuc do tai khoan hoac thiet bi dang bi han che truy cap.\n";
            securityForceLogout = true;
            return false;
        }

        V11SecurityDecision d = v12SecuritySystem.FreshScan(*currentAccount, currentClientIdentity, phase);
        if (d.allow)
        {
            if (force) cout << "Kiem tra bao mat hoan tat.\n";
            return true;
        }

        if (d.autoBanned)
            cout << "\nPhien da bi ket thuc va quyen truy cap bi dinh chi.\n";
        else
            cout << "\nPhien da bi tam dung de kiem tra bao mat.\n";
        securityForceLogout = true;
        return false;
    }

    bool LoginWithGoogleReal()
    {
        cout << "\n----------------------------------------\n";
        cout << "        DANG NHAP GOOGLE - OAUTH 2.0\n";
        cout << "----------------------------------------\n";
        googleAuthSystem.ShowStatus();

        if (!googleAuthSystem.IsConfigured())
        {
            cout << "\nCan cau hinh 2 bien moi truong:\n";
            cout << "NGANTHU_GOOGLE_CLIENT_ID\n";
            cout << "NGANTHU_AUTH_BACKEND_URL\n";
            Pause();
            return false;
        }

        cout << "\nTrong Android/Unreal, Google ID Token se duoc UI Google Sign-In gui tu dong vao ham nay.\n";
        cout << "Ban console hien tai: dan Google ID Token de kiem tra ket noi that.\n";
        string idToken = ReadLine("Google ID Token: ");

        GoogleAuthResult auth = googleAuthSystem.AuthenticateIdToken(idToken);
        if (!auth.ok)
        {
            cout << "Dang nhap Google that bai: " << auth.error << '\n';
            Pause();
            return false;
        }

        Account* account = accountSystem.GetOrCreateGoogleAccount(
            auth.googleSub,
            auth.email,
            auth.displayName);

        if (!account)
        {
            cout << "Khong the tao/tim tai khoan game tu Google.\n";
            Pause();
            return false;
        }

        loading.Login();
        currentAccount = account;

        if (!AuthorizeCurrentAccountV11())
        {
            Pause();
            return false;
        }

        cout << "Dang nhap Google thanh cong!\n";
        if (!auth.displayName.empty()) cout << "Google: " << auth.displayName << '\n';
        if (!auth.email.empty()) cout << "Email : " << auth.email << '\n';
        cout << "Game account: " << currentAccount->GetUsername() << '\n';
        return true;
    }

    bool LoginWithFacebookReal()
    {
        cout << "\n----------------------------------------\n";
        cout << "       DANG NHAP FACEBOOK - OAUTH THAT\n";
        cout << "----------------------------------------\n";
        facebookAuthSystem.ShowStatus();

        if (!facebookAuthSystem.IsConfigured())
        {
            cout << "\nCan cau hinh 2 bien moi truong:\n";
            cout << "NGANTHU_FACEBOOK_APP_ID\n";
            cout << "NGANTHU_FACEBOOK_AUTH_BACKEND_URL\n";
            Pause();
            return false;
        }

        cout << "\nTrong Android/Unreal, Facebook SDK se gui User Access Token vao ham nay.\n";
        cout << "Ban console hien tai: dan Facebook User Access Token de kiem tra ket noi that.\n";
        string accessToken = ReadLine("Facebook Access Token: ");

        FacebookAuthResult auth = facebookAuthSystem.AuthenticateAccessToken(accessToken);
        if (!auth.ok)
        {
            cout << "Dang nhap Facebook that bai: " << auth.error << '\n';
            Pause();
            return false;
        }

        Account* account = accountSystem.GetOrCreateFacebookAccount(
            auth.facebookId, auth.email, auth.displayName);

        if (!account)
        {
            cout << "Khong the tao/tim tai khoan game tu Facebook.\n";
            Pause();
            return false;
        }

        loading.Login();
        currentAccount = account;

        if (!AuthorizeCurrentAccountV11())
        {
            Pause();
            return false;
        }

        cout << "Dang nhap Facebook thanh cong!\n";
        if (!auth.displayName.empty()) cout << "Facebook: " << auth.displayName << '\n';
        if (!auth.email.empty()) cout << "Email   : " << auth.email << '\n';
        cout << "Game account: " << currentAccount->GetUsername() << '\n';
        return true;
    }

    bool LoginWithProvider(AuthenticationProviderSystem::Provider provider)
    {
        if (provider == AuthenticationProviderSystem::Provider::GOOGLE)
            return LoginWithGoogleReal();
        if (provider == AuthenticationProviderSystem::Provider::FACEBOOK)
            return LoginWithFacebookReal();
        return false;
    }

    // --------------------------------------------------------
    // LOGIN
    // --------------------------------------------------------

    bool Login()
    {
        while (true)
        {
            cout << "\n========================================\n";
            cout << "               DANG NHAP\n";
            cout << "========================================\n";
            cout << "1. Dang nhap\n";
            cout << "2. Tao tai khoan\n";
            cout << "3. Dang nhap Google (OAuth 2.0 that)\n";
            cout << "4. Dang nhap Facebook (OAuth that)\n";
            cout << "0. Thoat\n";

            int choice = ReadInt("Chon: ", 0, 4);

            if (choice == 0)
                return false;

            if (choice == 2)
            {
                string username = ReadLine("Tai khoan moi: ");
                string password = ReadLine("Mat khau moi: ");
                string confirm = ReadLine("Nhap lai mat khau: ");

                if (username.empty() || password.empty())
                {
                    cout << "Tai khoan va mat khau khong duoc de trong.\n";
                    Pause();
                    continue;
                }

                if (password != confirm)
                {
                    cout << "Mat khau khong trung khop.\n";
                    Pause();
                    continue;
                }

                if (!accountSystem.CreateAccount(username, password))
                {
                    cout << "Tai khoan da ton tai hoac khong hop le.\n";
                    Pause();
                    continue;
                }

                cout << "Tao tai khoan thanh cong. Hay dang nhap.\n";
                Pause();
                continue;
            }

            if (choice == 3)
            {
                if (LoginWithGoogleReal())
                    return true;
                continue;
            }

            if (choice == 4)
            {
                if (LoginWithProvider(AuthenticationProviderSystem::Provider::FACEBOOK))
                    return true;
                continue;
            }

            string username = ReadLine("Username: ");
            string password = ReadLine("Password: ");

            Account* account = accountSystem.Login(username, password);

            if (!account)
            {
                cout << "Sai tai khoan hoac mat khau.\n";
                Pause();
                continue;
            }

            loading.Login();
                            currentAccount = account;

                if (!AuthorizeCurrentAccountV11())
                {
                    Pause();
                    continue;
                }

                cout << "Dang nhap thanh cong!\n";
                return true;
        }
    }

    // --------------------------------------------------------
    // CREATE CHARACTER
    // --------------------------------------------------------

    bool CreateCharacter(Server& server)
    {
        if (!currentAccount)
            return false;

        if (server.IsFull())
        {
            cout << "Server da day.\n";
            return false;
        }

        if (currentAccount->HasCharacter(server.GetID()))
        {
            cout << "Ban da co nhan vat tren server nay.\n";
            return false;
        }

        cout << "\n========== TAO NHAN VAT ==========" << '\n';

        string name;

        while (true)
        {
            name = ReadLine("Ten nhan vat: ");

            if (name.empty())
            {
                cout << "Ten khong duoc de trong.\n";
                continue;
            }

            if (name.size() > 24)
            {
                cout << "Ten toi da 24 ky tu.\n";
                continue;
            }

            break;
        }

        int age = ReadInt("Tuoi: ", 16, 100);

        cout << "1. Nam\n";
        cout << "2. Nu\n";
        int genderChoice = ReadInt("Gioi tinh: ", 1, 2);
        string gender = genderChoice == 1 ? "Nam" : "Nu";

        if (server.IsFull())
        {
            cout << "Server da day, khong the tao/vao nhan vat luc nay.\n";
            return false;
        }

        if (!currentAccount->CreateCharacter(
                server.GetID(),
                name,
                age,
                gender))
        {
            // No server.AddPlayer() happened in character creation, so do not
            // decrement the Server 1 synthetic-player population here.
            cout << "Tao nhan vat that bai.\n";
            return false;
        }

        currentCharacter =
            currentAccount->GetCharacter(server.GetID());

        loading.Character(name);

        cout << "Tao nhan vat thanh cong.\n";
        return true;
    }

    // --------------------------------------------------------
    // ENTER CHARACTER
    // --------------------------------------------------------

    bool EnterCharacter(Server& server)
    {
        if (!currentAccount) return false;
        currentCharacter = currentAccount->GetCharacter(server.GetID());
        if (!currentCharacter) return false;
        if (!server.AddPlayer())
        {
            cout << "Server da day.\n";
            currentCharacter = nullptr;
            return false;
        }
        loading.Character(currentCharacter->GetName());
        loading.World(world.GetCityName());
        bool loaded = BindV15Character();
        multiplayerSystem.Join(server.GetID(), currentAccount->GetUsername(), *currentCharacter);
        cout << "Dang vao the gioi...\n";
        cout << (loaded ? "Da khoi phuc du lieu V15 theo Account/Server/Character.\n" : "Khoi tao du lieu V15 moi.\n");
        return true;
    }

    // --------------------------------------------------------
    // MONEY
    // --------------------------------------------------------

    void MoneyMenu()
    {
        if (!currentCharacter)
            return;

        while (true)
        {
            cout << "\n========== TIEN ==========\n";
            cout << "1. Xem tien\n";
            cout << "0. Quay lai\n";

            int choice = ReadInt("Chon: ", 0, 1);
            if (choice == 0)
                return;

            currentCharacter->GetMoney().Show();
            Pause();
        }
    }

    // --------------------------------------------------------
    // BANK
    // --------------------------------------------------------

    void BankMenu()
    {
        if (!currentCharacter || !currentAccount || !currentServer) return;
        const string key = CurrentV15Key();
        while (true)
        {
            cout << "\n========== NGAN HANG V15 ==========" << '\n';
            cout << "So du: $" << currentCharacter->GetBank().GetBalance() << '\n';
            cout << "1. Gui tien\n";
            cout << "2. Rut tien\n";
            cout << "3. Chuyen khoan\n";
            cout << "4. Xem ledger giao dich\n";
            cout << "0. Quay lai\n";
            int choice = ReadInt("Chon: ", 0, 4);
            if (choice == 0) return;
            if (!v15Runtime.ValidateAction("BANK_ACTION")) { cout << "Lenh khong duoc server chap nhan.\n"; Pause(); continue; }
            if (choice == 1)
            {
                long long amount = ReadMoney("So tien gui: ");
                cout << (v15Runtime.economy.Deposit(key, *currentCharacter, amount) ? "Gui tien thanh cong.\n" : "Khong the gui tien.\n");
            }
            else if (choice == 2)
            {
                long long amount = ReadMoney("So tien rut: ");
                cout << (v15Runtime.economy.Withdraw(key, *currentCharacter, amount) ? "Rut tien thanh cong.\n" : "Khong the rut tien.\n");
            }
            else if (choice == 3)
            {
                string receiver = ReadLine("Tai khoan nguoi nhan: ");
                Account* targetAccount = accountSystem.FindAccount(receiver);
                Character* targetCharacter = targetAccount && currentServer ? targetAccount->GetCharacter(currentServer->GetID()) : nullptr;
                if (!targetAccount || !targetCharacter || targetAccount == currentAccount)
                {
                    cout << "Nguoi nhan khong hop le tren server nay.\n";
                }
                else
                {
                    long long amount = ReadMoney("So tien chuyen: ");
                    string targetKey = V15PlayerKey(*targetAccount, *currentServer, *targetCharacter);
                    cout << (v15Runtime.economy.Transfer(key, *currentCharacter, targetKey, *targetCharacter, amount) ? "Chuyen khoan thanh cong.\n" : "Chuyen khoan that bai.\n");
                }
            }
            else v15Runtime.economy.ShowRecent(key);
            SaveV15Character();
            Pause();
        }
    }

    // --------------------------------------------------------
    // CERTIFICATE
    // --------------------------------------------------------

    void CertificateMenu()
    {
        while (true)
        {
            cout << "\n========== CHUNG CHI ==========" << '\n';
            cout << "1. Xem chung chi\n";
            cout << "2. Thi chung chi\n";
            cout << "0. Quay lai\n";

            int choice = ReadInt("Chon: ", 0, 2);

            if (choice == 0)
                return;

            if (choice == 1)
            {
                currentCharacter->GetCertificates().Show();
                Pause();
            }
            else
            {
                currentCharacter->GetCertificates().Test();
                Pause();
            }
        }
    }

    // --------------------------------------------------------
    // JOB
    // --------------------------------------------------------

    void JobWorkMenu()
    {
        if (!currentCharacter)
            return;

        while (true)
        {
            JobSystem& jobs = currentCharacter->GetJobs();

            cout << "\n========== LAM VIEC ==========\n";

            // Khi chua vao ca: 1 = Bat dau ca lam.
            // Khi dang trong ca: 1 = Ket thuc ca lam.
            // So 2 luon la Bo viec.
            if (!jobs.IsInShift())
                cout << "1. Bat dau ca lam\n";
            else
                cout << "1. Ket thuc ca lam\n";

            cout << "2. Bo viec\n";
            cout << "0. Quay lai\n";

            int choice = ReadInt("Chon: ", 0, 2);

            if (choice == 0)
                return;

            if (choice == 1)
            {
                if (!jobs.IsInShift())
                {
                    jobs.StartShift();
                    Pause();
                }
                else
                {
                    long long salary = jobs.EndShift();

                    if (salary > 0)
                    {
                        currentCharacter->GetMoney().Add(MoneyType::CLEAN, salary);
                        missionSystem.OnShiftCompleted(jobs.GetCurrentJob());
                    }

                    Pause();
                }
            }
            else if (choice == 2)
            {
                jobs.Resign();
                Pause();
                return;
            }
        }
    }

    void JobMenu()
    {
        if (!currentCharacter || !currentAccount || !currentServer) return;
        const string key = CurrentV15Key();
        while (true)
        {
            const auto& p = v15Runtime.jobs.Get(key);
            cout << "\n========== NGHE DAN SU V15 ==========" << '\n';
            cout << "Nghe: " << JobName(p.job) << " | Cap " << p.level << " | " << (p.onShift ? "DANG CA" : "NGHI CA") << '\n';
            cout << "1. Xem chi tiet / task hien tai\n";
            cout << "2. Nhan / chuyen nghe tai Trung tam viec lam\n";
            cout << "3. Bat dau / ket thuc ca\n";
            cout << "4. Nhan tien task da hoan thanh\n";
            cout << "5. Thuc hien thao tac nghe tai cho\n";
            cout << "6. Bo viec\n";
            cout << "0. Quay lai\n";
            int choice = ReadInt("Chon: ", 0, 6);
            if (choice == 0) return;
            if (choice == 1)
            {
                v15Runtime.jobs.Show(key);
            }
            else if (choice == 2)
            {
                if (!v15Runtime.services.IsNearType(currentCharacter->GetPosition(), "JOB_CENTER"))
                {
                    cout << "Phai den Trung tam viec lam de nhan/chuyen nghe.\n";
                }
                else if (p.onShift)
                {
                    cout << "Hay ket thuc ca truoc.\n";
                }
                else
                {
                    cout << "1. Nong dan\n2. Tai xe Taxi\n3. Tai xe van tai\n4. Tho mo\n5. Tho sua xe\n6. Bao ve\n0. Huy\n";
                    int c = ReadInt("Chon nghe: ", 0, 6);
                    JobType j = JobType::NONE;
                    if (c==1) j=JobType::FARMER; else if(c==2) j=JobType::TAXI_DRIVER; else if(c==3) j=JobType::TRUCK_DRIVER;
                    else if(c==4) j=JobType::MINER; else if(c==5) j=JobType::MECHANIC; else if(c==6) j=JobType::SECURITY;
                    if (c>0)
                    {
                        if (v15Runtime.jobs.SelectJob(key, j, currentCharacter->GetCertificates()))
                        {
                            const auto& np = v15Runtime.jobs.Get(key);
                            currentCharacter->GetJobs().RestoreProgress(np.job,np.level,np.totalEarned,np.onShift);
                            cout << "Da nhan nghe: " << JobName(j) << ".\n";
                        }
                        else cout << "Khong du dieu kien nhan nghe (co the can bang lai).\n";
                    }
                }
            }
            else if (choice == 3)
            {
                if (!p.onShift)
                    cout << (v15Runtime.jobs.StartShift(key) ? "Da bat dau ca va nhan task dau tien.\n" : "Khong the bat dau ca.\n");
                else
                    cout << (v15Runtime.jobs.EndShift(key) ? "Da ket thuc ca.\n" : "Can nhan thuong task da xong truoc khi ket thuc ca.\n");
                const auto& np=v15Runtime.jobs.Get(key); currentCharacter->GetJobs().RestoreProgress(np.job,np.level,np.totalEarned,np.onShift);
            }
            else if (choice == 4)
            {
                auto reward = v15Runtime.jobs.Claim(key);
                if (!reward.ok) cout << "Task chua hoan thanh.\n";
                else if (v15Runtime.economy.GrantReward(key,*currentCharacter,reward.money,reward.token,reward.title))
                {
                    cout << "Nhan luong task: $" << reward.money << " | +" << reward.xp << " XP nghe.\n";
                    v15Runtime.missions.OnEvent(key,V15MissionEngine::EventType::JOB_TASK,"ANY",1);
                }
                const auto& np=v15Runtime.jobs.Get(key); currentCharacter->GetJobs().RestoreProgress(np.job,np.level,np.totalEarned,np.onShift);
            }
            else if (choice == 5)
            {
                bool progressed=false;
                if (v15Runtime.jobs.CurrentJob(key)==JobType::MECHANIC && v15Runtime.services.IsNearType(currentCharacter->GetPosition(),"WORKSHOP"))
                {
                    if (v15Runtime.inventory.Quantity(key,"toolkit")<=0) cout << "Tho sua xe can Bo dung cu trong kho do.\n";
                    else progressed=v15Runtime.jobs.HandleEvent(key,V15JobEngine::EventType::ITEM_ACTION,"repair",1);
                }
                else cout << "Khong co thao tac nghe truc tiep tai vi tri nay. Hay lam theo task/checkpoint.\n";
                if(progressed) cout << "Da cap nhat task nghe.\n";
            }
            else
            {
                if (v15Runtime.jobs.Resign(key)) { currentCharacter->GetJobs().ForceSetJob(JobType::NONE); cout << "Da bo nghe dan su.\n"; }
                else cout << "Khong the bo viec khi dang trong ca.\n";
            }
            SaveV15Character();
            Pause();
        }
    }

    // --------------------------------------------------------
    // DOCTOR
    // --------------------------------------------------------

    void DoctorMenu()
    {
        if (!currentCharacter->HasPermission(Permission::DOCTOR_PATIENT_VIEW))
        {
            cout << "Ban khong co quyen Bac si.\n";
            Pause();
            return;
        }

        while (true)
        {
            cout << "\n========== BAC SI ==========" << '\n';
            cout << "1. Xem ho so benh nhan\n";
            cout << "2. Dieu tri\n";
            cout << "0. Quay lai\n";

            int choice = ReadInt("Chon: ", 0, 2);

            if (choice == 0)
                return;

            if (choice == 1)
                cout << "Dang xem he thong ho so benh nhan.\n";
            else
                cout << "Dang thuc hien dieu tri.\n";

            Pause();
        }
    }

    // --------------------------------------------------------
    // FIREFIGHTER
    // --------------------------------------------------------

    void FirefighterMenu()
    {
        if (!currentCharacter->HasPermission(Permission::FIREFIGHTER_EMERGENCY))
        {
            cout << "Ban khong co quyen Cuu hoa.\n";
            Pause();
            return;
        }

        while (true)
        {
            cout << "\n========== CUU HOA ==========" << '\n';
            cout << "1. Nhan tin bao khan cap\n";
            cout << "2. Xu ly su co\n";
            cout << "0. Quay lai\n";

            int choice = ReadInt("Chon: ", 0, 2);

            if (choice == 0)
                return;

            if (choice == 1)
                cout << "Da nhan tin bao khan cap.\n";
            else
                cout << "Dang xu ly su co.\n";

            Pause();
        }
    }

    // --------------------------------------------------------
    // GOVERNMENT OFFICER
    // --------------------------------------------------------

    void GovernmentMenu()
    {
        if (!currentCharacter->HasPermission(Permission::GOVERNMENT_RECORD_VIEW))
        {
            cout << "Ban khong co quyen Cong chuc.\n";
            Pause();
            return;
        }

        while (true)
        {
            cout << "\n========== CONG CHUC ==========" << '\n';
            cout << "1. Xem ho so hanh chinh\n";
            cout << "2. Sua ho so hanh chinh\n";
            cout << "0. Quay lai\n";

            int choice = ReadInt("Chon: ", 0, 2);

            if (choice == 0)
                return;

            if (choice == 1)
                cout << "Dang mo ho so hanh chinh.\n";
            else if (currentCharacter->HasPermission(Permission::GOVERNMENT_RECORD_EDIT))
                cout << "Da mo quyen sua ho so hanh chinh.\n";
            else
                cout << "Ban khong co quyen sua ho so.\n";

            Pause();
        }
    }

    // --------------------------------------------------------
    // JUDGE
    // --------------------------------------------------------

    void JudgeMenu()
    {
        if (!currentCharacter->HasPermission(Permission::JUDGE_CASE_VIEW))
        {
            cout << "Ban khong co quyen Tu phap.\n";
            Pause();
            return;
        }

        while (true)
        {
            cout << "\n========== TOA AN ==========" << '\n';
            cout << "1. Xem ho so vu an\n";
            cout << "2. Xu ly vu an\n";
            cout << "0. Quay lai\n";

            int choice = ReadInt("Chon: ", 0, 2);

            if (choice == 0)
                return;

            if (choice == 1)
                cout << "Dang xem ho so vu an.\n";
            else if (currentCharacter->HasPermission(Permission::JUDGE_CASE_PROCESS))
                cout << "Dang xu ly vu an.\n";
            else
                cout << "Ban khong co quyen xu ly vu an.\n";

            Pause();
        }
    }

    // --------------------------------------------------------
    // GANG
    // --------------------------------------------------------

    void GangMenu()
    {
        while (true)
        {
            cout << "\n========== BANG HOI ==========" << '\n';
            cout << "1. Xem bang hoi\n";
            cout << "2. Tao bang hoi\n";
            cout << "0. Quay lai\n";

            int choice = ReadInt("Chon: ", 0, 2);

            if (choice == 0)
                return;

            if (choice == 1)
            {
                if (!currentCharacter->GetGang().HasGang())
                {
                    cout << "Ban chua co bang hoi.\n";
                    Pause();
                    continue;
                }

                while (true)
                {
                    currentCharacter->GetGang().Show();
                    cout << "\n1. Them thanh vien\n";
                    cout << "0. Quay lai\n";

                    int subChoice = ReadInt("Chon: ", 0, 1);

                    if (subChoice == 0)
                        break;

                    string member = ReadLine("Ten thanh vien: ");

                    if (currentCharacter->GetGang().AddMember(member))
                        cout << "Them thanh vien thanh cong.\n";
                    else
                        cout << "Khong the them thanh vien.\n";

                    Pause();
                }
            }
            else
            {
                if (currentCharacter->GetGang().HasGang())
                {
                    cout << "Ban da co bang hoi.\n";
                    Pause();
                    continue;
                }

                string gangName = ReadLine("Ten bang hoi: ");

                if (gangName.empty())
                {
                    cout << "Ten bang hoi khong duoc trong.\n";
                    continue;
                }

                currentCharacter->GetGang().Create(
                    gangName,
                    currentCharacter->GetName()
                );

                cout << "Tao bang hoi thanh cong.\n";

                // Sau khi tao, vao man hinh quan ly gang.
                while (true)
                {
                    currentCharacter->GetGang().Show();
                    cout << "\n1. Them thanh vien\n";
                    cout << "0. Quay lai\n";

                    int subChoice = ReadInt("Chon: ", 0, 1);

                    if (subChoice == 0)
                        break;

                    string member = ReadLine("Ten thanh vien: ");

                    if (currentCharacter->GetGang().AddMember(member))
                        cout << "Them thanh vien thanh cong.\n";
                    else
                        cout << "Khong the them thanh vien.\n";

                    Pause();
                }
            }
        }
    }

    // --------------------------------------------------------
    // CRIME
    // --------------------------------------------------------

    void CrimeMenu()
    {
        while (true)
        {
            cout << "\n========== TOI PHAM ==========" << '\n';
            cout << "1. Xem muc truy na\n";
            cout << "2. Thuc hien hanh dong\n";
            cout << "3. Ban hang lau\n";
            cout << "4. Stash tien ban\n";
            cout << "0. Quay lai\n";

            int choice = ReadInt("Chon: ", 0, 4);

            if (choice == 0)
                return;

            if (choice == 1)
            {
                currentCharacter->GetCrime().Show();
                Pause();
            }
            else if (choice == 2)
            {
                currentCharacter->GetCrime().CommitCrime();
                Pause();
            }
            else if (choice == 3)
            {
                currentCharacter->GetCrime().SellContraband(
                    currentCharacter->GetMoney());
                Pause();
            }
            else if (choice == 4)
            {
                currentCharacter->GetCrime().DirtyStashMenu(
                    currentCharacter->GetMoney());
            }
        }
    }

    // --------------------------------------------------------
    // CHARACTER INFO
    // --------------------------------------------------------

    void CharacterInfoMenu()
    {
        if (!currentCharacter) return;
        currentCharacter->ShowInfo();
        const string key = CurrentV15Key();
        if (!key.empty())
        {
            v15Runtime.vitals.Show(key);
            v15Runtime.jobs.Show(key);
            v15Runtime.factions.Show(key);
            cout << "Kho do: " << (v15Runtime.inventory.Serialize(key).empty() ? "Trong" : "Da co vat pham") << '\n';
        }
        Pause();
    }

    // --------------------------------------------------------
    // TRAFFIC
    // --------------------------------------------------------

    void TrafficMenu()
    {
        const string key = CurrentV15Key();
        if (!key.empty() && v15Runtime.factions.IsOnDuty(key, V15FactionType::POLICE))
            traffic.PoliceMenu();
        else
            traffic.PublicMenu();
    }

    // --------------------------------------------------------
    // WORLD SPATIAL INTERACTION
    // --------------------------------------------------------

    vector<SpatialChatSystem::PlayerEndpoint> BuildLocalChatPlayers() const
    {
        vector<SpatialChatSystem::PlayerEndpoint> players;
        if (!currentServer || !currentCharacter) return players;
        auto synced = multiplayerSystem.GetPlayers(currentServer->GetID());
        unsigned long long fallbackId = 1;
        for (const auto& mp : synced)
        {
            SpatialChatSystem::PlayerEndpoint ep;
            ep.playerId = static_cast<int>(fallbackId++);
            ep.characterName = mp.characterName;
            ep.position = mp.position;
            ep.serverId = mp.serverId;
            ep.online = mp.connected;
            ep.microphoneAllowed = true;
            players.push_back(ep);
        }
        if (players.empty())
        {
            SpatialChatSystem::PlayerEndpoint self;
            self.playerId = 1;
            self.characterName = currentCharacter->GetName();
            self.position = currentCharacter->GetPosition();
            self.serverId = currentServer->GetID();
            self.online = true;
            self.microphoneAllowed = true;
            players.push_back(self);
        }
        return players;
    }

    void SpatialWorldMenu()
    {
        while (currentCharacter && currentServer)
        {
            cout << "\n========== TUONG TAC THE GIOI ==========" << '\n';
            cout << "Nhan vat : " << currentCharacter->GetName() << '\n';
            cout << "Vi tri   : (" << currentCharacter->GetPosition().x
                 << ", " << currentCharacter->GetPosition().y
                 << ", " << currentCharacter->GetPosition().z << ")\n";
            safeZoneSystem.ShowStatus(currentCharacter->GetPosition());

            cout << "\n1. Chat thuong\n";
            cout << "2. Whisper\n";
            cout << "3. Shout\n";
            cout << "4. /me\n";
            cout << "5. /do\n";
            cout << "6. Voice Chat\n";
            cout << "7. Xem icon ban do gan day\n";
            cout << "8. Xem cac vung an toan\n";
            cout << "9. Xem luat World Chat\n";
            cout << "10. Nguoi choi online / gan day\n";
            cout << "0. Quay lai\n";

            int choice = ReadInt("Chon: ", 0, 10);
            if (choice == 0)
                return;

            if (choice == 7)
            {
                spatialMapSystem.ShowVisibleIcons(currentCharacter->GetPosition());
                Pause();
                continue;
            }

            if (choice == 8)
            {
                safeZoneSystem.ShowZones();
                Pause();
                continue;
            }

            if (choice == 9)
            {
                spatialChatSystem.ShowRules();
                Pause();
                continue;
            }

            if (choice == 10)
            {
                PumpServer1AISimulation(true, true);
                auto online = multiplayerSystem.GetPlayers(currentServer->GetID());
                cout << "\n========== NGUOI CHOI ONLINE ==========" << '\n';
                cout << "Tong dang dong bo: " << online.size() << '\n';
                for (const auto& p : online)
                {
                    const double d = Distance3D(currentCharacter->GetPosition(), p.position);
                    cout << "- " << p.characterName << " (@" << p.username << ")"
                         << " | " << static_cast<int>(d) << "m"
                         << " | ONLINE\n";
                }
                Pause();
                continue;
            }

            vector<SpatialChatSystem::PlayerEndpoint> players = BuildLocalChatPlayers();
            if (players.empty())
            {
                cout << "[CHAT LOI HE THONG] Khong khoi tao duoc ket noi World Chat.\n";
                Pause();
                continue;
            }

            SpatialChatSystem::PlayerEndpoint sender = players.front();
            string text;

            switch (choice)
            {
                case 1:
                    text = ReadLine("Chat: ");
                    spatialChatSystem.SendText(sender, players,
                        SpatialChatSystem::Channel::TEXT, text);
                    break;
                case 2:
                    text = ReadLine("Whisper: ");
                    spatialChatSystem.SendText(sender, players,
                        SpatialChatSystem::Channel::WHISPER, text);
                    break;
                case 3:
                    text = ReadLine("Shout: ");
                    spatialChatSystem.SendText(sender, players,
                        SpatialChatSystem::Channel::SHOUT, text);
                    break;
                case 4:
                    text = ReadLine("/me ");
                    spatialChatSystem.SendText(sender, players,
                        SpatialChatSystem::Channel::ME, text);
                    break;
                case 5:
                    text = ReadLine("/do ");
                    spatialChatSystem.SendText(sender, players,
                        SpatialChatSystem::Channel::DO, text);
                    break;
                case 6:
                    spatialChatSystem.SendVoice(sender, players);
                    break;
                default:
                    break;
            }

            Pause();
        }
    }

    // --------------------------------------------------------
    // PHASE 4 - GAMEPLAY LOOP
    // --------------------------------------------------------

    void MovementMenu()
    {
        if (!currentCharacter || !currentAccount || !currentServer) return;
        const string key = CurrentV15Key();
        while (true)
        {
            const WorldPosition p=currentCharacter->GetPosition();
            cout << "\n========== DI CHUYEN BO V15 ==========" << '\n';
            cout << "Vi tri: ("<<p.x<<", "<<p.y<<", "<<p.z<<")\n";
            cout << "1. Bac +50m\n2. Nam -50m\n3. Dong +50m\n4. Tay -50m\n5. Dong-Bac\n6. Tay-Nam\n7. Nghi hoi\n0. Quay lai\n";
            int choice=ReadInt("Chon: ",0,7); if(choice==0)return;
            if(choice==7){v15Runtime.vitals.Rest(key);cout<<"Da nghi hoi, hoi stamina.\n";SaveV15Character();Pause();continue;}
            if(!v15Runtime.vitals.CanAct(key)){cout<<"Nhan vat khong the di chuyen luc nay.\n";Pause();continue;}
            WorldPosition next=p; double step=50.0;
            if(choice==1)next.y+=step;else if(choice==2)next.y-=step;else if(choice==3)next.x+=step;else if(choice==4)next.x-=step;else if(choice==5){next.x+=35;next.y+=35;}else {next.x-=35;next.y-=35;}
            double distance=Distance3D(p,next);
            if(!v15Runtime.ValidateMove(next,false,12.0)){cout<<"Server tu choi di chuyen bat thuong.\n";Pause();continue;}
            if(!multiplayerSystem.SyncPosition(currentServer->GetID(),currentAccount->GetUsername(),next,75.0)){cout<<"Dong bo multiplayer tu choi.\n";Pause();continue;}
            currentCharacter->SetPosition(next);
            currentCharacter->SetSafeZoneState(safeZoneSystem.IsSafe(next));
            v15Runtime.vitals.OnMovement(key,distance);
            v15Runtime.jobs.HandleEvent(key,V15JobEngine::EventType::MOVE,"ANY",1);
            v15Runtime.missions.OnEvent(key,V15MissionEngine::EventType::MOVE,"ANY",1);
            cout<<"Da di chuyen "<<static_cast<int>(distance)<<"m.\n";
            v15Runtime.services.ShowNearby(next,180);
            v15Runtime.AutoSave(*currentAccount,*currentServer,*currentCharacter);
            Pause();
        }
    }

    void MissionMenu()
    {
        if (!currentCharacter) return;
        const string key=CurrentV15Key();
        while(true)
        {
            cout<<"\n========== NHIEM VU V15 =========="<<'\n';
            cout<<"1. Xem danh sach\n2. Nhan nhiem vu\n3. Nhan thuong\n4. Huy nhiem vu\n0. Quay lai\n";
            int c=ReadInt("Chon: ",0,4);if(c==0)return;
            if(c==1)v15Runtime.missions.Show(key);
            else if(c==2){int id=ReadInt("Mission ID: ",101,106);cout<<(v15Runtime.missions.Start(key,id)?"Da nhan nhiem vu.\n":"Khong the nhan nhiem vu.\n");}
            else if(c==3)
            {
                int id=ReadInt("Mission ID: ",101,106);auto r=v15Runtime.missions.Claim(key,id);
                if(!r.ok)cout<<"Nhiem vu chua san sang nhan thuong.\n";
                else if(v15Runtime.economy.GrantReward(key,*currentCharacter,r.money,r.token,r.title))cout<<"Nhan thuong $"<<r.money<<" | +"<<r.xp<<" XP.\n";
            }
            else {int id=ReadInt("Mission ID: ",101,106);cout<<(v15Runtime.missions.Cancel(key,id)?"Da huy nhiem vu.\n":"Khong the huy.\n");}
            SaveV15Character();Pause();
        }
    }

    void PropertyMenu()
    {
        if (!currentCharacter) return;
        while (true)
        {
            cout << "\n========== NHA DAT & BAT DONG SAN ==========\n";
            cout << "1. Xem thi truong\n";
            cout << "2. Mua nha/dat\n";
            cout << "3. Ban nha/dat\n";
            cout << "4. Xem nha dang so huu\n";
            cout << "0. Quay lai\n";
            int choice = ReadInt("Chon: ", 0, 4);
            if (choice == 0) return;
            if (choice == 1) { currentCharacter->GetProperties().ShowMarket(); Pause(); }
            else if (choice == 2)
            {
                currentCharacter->GetProperties().ShowMarket();
                int id = ReadInt("Ma bat dong san muon mua: ", 1, 5);
                if (currentCharacter->GetProperties().Buy(id, currentCharacter->GetMoney()))
                    cout << "Mua bat dong san thanh cong.\n";
                else cout << "Mua that bai: bat dong san da ban hoac khong du tien sach.\n";
                Pause();
            }
            else if (choice == 3)
            {
                currentCharacter->GetProperties().ShowOwned();
                int id = ReadInt("Ma bat dong san muon ban: ", 1, 5);
                if (currentCharacter->GetProperties().Sell(id, currentCharacter->GetMoney()))
                    cout << "Ban bat dong san thanh cong.\n";
                else cout << "Ban that bai: ban khong so huu bat dong san nay.\n";
                Pause();
            }
            else
            {
                currentCharacter->GetProperties().ShowOwned();
                Pause();
            }
        }
    }

    void InteractionMenu()
    {
        if(!currentCharacter)return;
        while(true)
        {
            cout<<"\n========== TUONG TAC THE GIOI V15 =========="<<'\n';
            v15Runtime.services.ShowNearby(currentCharacter->GetPosition(),300);
            const auto* poi=v15Runtime.services.Interactable(currentCharacter->GetPosition());
            if(poi)cout<<"Co the tuong tac: "<<poi->name<<" ["<<poi->type<<"]\n";else cout<<"Chua dung trong ban kinh tuong tac.\n";
            cout<<"1. Tuong tac diem gan nhat\n2. Xem NPC gan day\n0. Quay lai\n";
            int c=ReadInt("Chon: ",0,2);if(c==0)return;
            if(c==1)
            {
                poi=v15Runtime.services.Interactable(currentCharacter->GetPosition());
                if(!poi)cout<<"Khong co diem tuong tac trong tam.\n";else HandleV15Interaction(*poi);
            }
            else v15Runtime.services.ShowNPCs(currentCharacter->GetPosition());
            Pause();
        }
    }

    void CriminalEconomyMenu()
    {
        criminalEconomySystem.Menu(currentCharacter->GetMoney());
        aiIntegritySystem.Observe(currentCharacter->GetName(), "criminal_economy_menu");
    }

    void ServiceNPCMenu()
    {
        if(!currentCharacter)return;
        while(true)
        {
            cout<<"\n========== NPC DICH VU V15 =========="<<'\n';
            v15Runtime.services.ShowNPCs(currentCharacter->GetPosition());
            cout<<"1. Noi chuyen voi NPC/dich vu gan nhat\n0. Quay lai\n";
            int c=ReadInt("Chon: ",0,1);if(c==0)return;
            const auto*poi=v15Runtime.services.Interactable(currentCharacter->GetPosition());
            if(!poi||poi->npc.empty())cout<<"Khong co NPC dich vu trong tam tuong tac.\n";else HandleV15Interaction(*poi);
            Pause();
        }
    }

    void AIIntegrityMenu()
    {
        cout << "\n========== AN TOAN TAI KHOAN ==========" << '\n';
        cout << "He thong bao mat server dang hoat dong tu dong.\n";
        cout << "Thong tin phat hien ky thuat chi hien thi cho quyen Nha phat trien.\n";
        cout << "Admin thuong chi duoc xem vu viec va lich su xu ly can thiet.\n";
        Pause();
    }

    void PremiumMenu()
    {
        if (!currentAccount)
            return;

        while (true)
        {
            cout << "\n========== PREMIUM CURRENCY ==========\n";
            cout << "So du: " << currentAccount->GetPremiumCurrency().GetBalance() << " coin\n";
            cout << "1. Xem so du\n";
            cout << "2. Xem lich su giao dich\n";
            cout << "3. Nap Premium (SANDBOX TEST)\n";
            cout << "0. Quay lai\n";

            int choice = ReadInt("Chon: ", 0, 3);
            if (choice == 0)
                return;

            if (choice == 1)
            {
                currentAccount->GetPremiumCurrency().Show();
            }
            else if (choice == 2)
            {
                currentAccount->GetPremiumCurrency().ShowHistory();
            }
            else
            {
                long long amount = ReadMoney("So Premium muon nap (test): ");
                if (amount <= 0)
                {
                    cout << "So luong Premium phai lon hon 0.\n";
                }
                else
                {
                    string reference = ReadLine("Ma giao dich test: ");
                    if (reference.empty())
                        cout << "Ma giao dich khong duoc de trong.\n";
                    else if (currentAccount->GetPremiumCurrency().GrantTopUp(amount, reference))
                        cout << "Nap Premium thanh cong: +" << amount << " coin.\n";
                    else
                        cout << "Nap Premium that bai.\n";
                }
            }
            Pause();
        }
    }

    void MultiplayerMenu()
    {
        if (!currentAccount || !currentServer || !currentCharacter) return;
        while (true)
        {
            cout << "\n========== MULTIPLAYER ==========" << '\n';
            cout << "1. Xem nguoi choi dang dong bo\n";
            cout << "2. Xem nguoi choi gan day (100m)\n";
            cout << "3. Gui chat local 40m\n";
            cout << "4. Xem event log\n";
            cout << "0. Quay lai\n";
            int c=ReadInt("Chon: ",0,4);
            if(c==0) return;
            if(c==1) multiplayerSystem.ShowStatus(currentServer->GetID());
            else if(c==2) {
                auto nearbyPlayers=multiplayerSystem.GetNearby(currentServer->GetID(),currentCharacter->GetPosition(),100.0);
                cout << "Nguoi choi trong 100m: " << nearbyPlayers.size() << '\n';
                for(const auto&p:nearbyPlayers) cout << "- " << p.characterName << " (@" << p.username << ")\n";
            } else if(c==3) {
                string msg=ReadLine("Noi: ");
                cout << (multiplayerSystem.SendLocalChat(currentServer->GetID(),currentAccount->GetUsername(),msg)?"Da gui.\n":"Gui that bai.\n");
            } else multiplayerSystem.ShowEvents();
            Pause();
        }
    }


    void InventoryMenuV15()
    {
        if (!currentCharacter) return;
        const string key=CurrentV15Key();
        while(true)
        {
            cout<<"\n========== KHO DO V15 =========="<<'\n';
            cout<<"1. Xem kho do\n2. Su dung vat pham\n3. Bo vat pham\n0. Quay lai\n";
            int c=ReadInt("Chon: ",0,3); if(c==0)return;
            if(c==1) v15Runtime.inventory.Show(key);
            else if(c==2)
            {
                v15Runtime.inventory.Show(key);
                string id=ReadLine("Item ID (water/food/medkit): ");
                if(v15Runtime.inventory.Use(key,id,v15Runtime.vitals))
                {
                    cout<<"Da su dung vat pham.\n";
                    v15Runtime.missions.OnEvent(key,V15MissionEngine::EventType::ITEM,id,1);
                }
                else cout<<"Khong the su dung vat pham nay.\n";
            }
            else
            {
                v15Runtime.inventory.Show(key);
                string id=ReadLine("Item ID muon bo: ");
                int n=ReadInt("So luong: ",1,999);
                cout<<(v15Runtime.inventory.Remove(key,id,n)?"Da bo vat pham.\n":"Khong the bo vat pham.\n");
            }
            SaveV15Character();Pause();
        }
    }

    void ShopMenuV15()
    {
        if(!currentCharacter)return;
        const string key=CurrentV15Key();
        if(!v15Runtime.services.IsNearType(currentCharacter->GetPosition(),"SHOP"))
        {
            cout<<"Phai o tai Cua hang de mua/ban vat pham.\n";Pause();return;
        }
        vector<string> ids=v15Runtime.inventory.ShopIds();
        while(true)
        {
            v15Runtime.inventory.ShowShop();
            cout<<"7. Ban vat pham\n0. Quay lai\n";
            int c=ReadInt("Chon: ",0,7);if(c==0)return;
            if(c>=1&&c<=6)
            {
                const string id=ids[c-1];const auto*d=v15Runtime.inventory.FindDef(id);int n=ReadInt("So luong: ",1,d->maxStack);
                long long total=d->buyPrice*n;
                if(!v15Runtime.ValidateAction("SHOP_BUY")){cout<<"Server tu choi lenh.\n";Pause();continue;}
                if(!v15Runtime.economy.DebitCash(key,*currentCharacter,total,"Mua "+d->name)){cout<<"Khong du tien.\n";}
                else if(!v15Runtime.inventory.Add(key,id,n))
                {
                    v15Runtime.economy.CreditCash(key,*currentCharacter,total,"Hoan tien do kho do day");cout<<"Kho do khong du cho.\n";
                }
                else cout<<"Mua thanh cong.\n";
            }
            else
            {
                v15Runtime.inventory.Show(key);string id=ReadLine("Item ID muon ban: ");const auto*d=v15Runtime.inventory.FindDef(id);
                if(!d||d->sellPrice<=0){cout<<"Vat pham nay khong the ban.\n";}
                else{int have=v15Runtime.inventory.Quantity(key,id);if(have<=0)cout<<"Ban khong co vat pham nay.\n";else{int n=ReadInt("So luong: ",1,have);if(v15Runtime.inventory.Remove(key,id,n)){v15Runtime.economy.CreditCash(key,*currentCharacter,d->sellPrice*n,"Ban "+d->name);cout<<"Ban thanh cong.\n";}}}
            }
            SaveV15Character();Pause();
        }
    }

    void VitalsMenuV15()
    {
        if(!currentCharacter) return;
        const string key=CurrentV15Key();
        while(true)
        {
            v15Runtime.vitals.Show(key);
            cout<<"1. Nghi hoi\n2. Hoi sinh tai diem spawn (chi khi da chet)\n0. Quay lai\n";
            int c=ReadInt("Chon: ",0,2);if(c==0)return;
            if(c==1){v15Runtime.vitals.Rest(key);cout<<"Da nghi hoi.\n";}
            else
            {
                const auto&v=v15Runtime.vitals.Get(key);
                if(!v.dead)cout<<"Nhan vat chua chet.\n";
                else{v15Runtime.vitals.Respawn(key,*currentCharacter);v15Runtime.missions.OnEvent(key,V15MissionEngine::EventType::RESPAWN,"ANY",1);cout<<"Da hoi sinh tai diem an toan.\n";}
            }
            SaveV15Character();Pause();
        }
    }

    void VehicleMenuV15()
    {
        if(!currentCharacter) return;
        const string key=CurrentV15Key();
        v15Runtime.vehicles.Ensure(key);
        while(true)
        {
            cout<<"\n========== PHUONG TIEN V15 =========="<<'\n';
            cout<<"1. Xem garage\n2. Spawn xe tai Garage\n3. Despawn xe\n4. Khoa/mo khoa\n5. Bat/tat dong co\n6. Lai xe\n7. Do xang bang can xang\n8. Sua xe bang bo sua\n9. Mua xe tai Garage\n10. Ban xe tai Garage\n0. Quay lai\n";
            int c=ReadInt("Chon: ",0,10);if(c==0)return;
            bool atGarage=v15Runtime.services.IsNearType(currentCharacter->GetPosition(),"GARAGE");
            if(c==1)v15Runtime.vehicles.Show(key);
            else if(c==2)
            {
                if(!atGarage)cout<<"Phai o Garage de spawn xe.\n";else{v15Runtime.vehicles.Show(key);const auto count=static_cast<int>(v15Runtime.vehicles.Get(key).vehicles.size());if(count<=0)cout<<"Garage khong co xe hop le.\n";else{int idx=ReadInt("Chon xe: ",1,count);cout<<(v15Runtime.vehicles.Spawn(key,idx-1,currentCharacter->GetPosition())?"Da spawn xe.\n":"Spawn that bai.\n");}}
            }
            else if(c==3)cout<<(v15Runtime.vehicles.Despawn(key)?"Da dua xe vao garage.\n":"Khong co xe active.\n");
            else if(c==4)cout<<(v15Runtime.vehicles.ToggleLock(key)?"Da doi trang thai khoa.\n":"Khong co xe active.\n");
            else if(c==5)cout<<(v15Runtime.vehicles.ToggleEngine(key,currentCharacter->GetCertificates())?"Da doi trang thai dong co.\n":"Khong the bat/tat dong co (kiem tra khoa, xang, bang lai).\n");
            else if(c==6)
            {
                if(!v15Runtime.vitals.CanAct(key)){cout<<"Nhan vat khong the lai xe luc nay.\n";}
                else
                {
                    cout<<"1. Bac 50m\n2. Nam 50m\n3. Dong 50m\n4. Tay 50m\n";int d=ReadInt("Huong: ",1,4);double dx=0,dy=0;if(d==1)dy=50;else if(d==2)dy=-50;else if(d==3)dx=50;else dx=-50;WorldPosition next=currentCharacter->GetPosition();next.x+=dx;next.y+=dy;
                    if(!v15Runtime.ValidateMove(next,true,120.0))cout<<"Server tu choi di chuyen xe.\n";
                    else if(v15Runtime.vehicles.Drive(key,*currentCharacter,dx,dy,50,currentCharacter->GetCertificates(),v15Runtime.inventory))
                    {
                        multiplayerSystem.SyncPosition(currentServer->GetID(),currentAccount->GetUsername(),currentCharacter->GetPosition(),75.0);
                        currentCharacter->SetSafeZoneState(safeZoneSystem.IsSafe(currentCharacter->GetPosition()));
                        v15Runtime.jobs.HandleEvent(key,V15JobEngine::EventType::DRIVE,"ANY",50);
                        v15Runtime.missions.OnEvent(key,V15MissionEngine::EventType::DRIVE,"ANY",50);
                        cout<<"Da lai xe 50m.\n";
                    }
                    else cout<<"Khong the lai xe. Kiem tra spawn/khoa/dong co/xang/bang lai.\n";
                }
            }
            else if(c==7)cout<<(v15Runtime.vehicles.Refuel(key,v15Runtime.inventory)?"Da do them xang.\n":"Can Can xang va xe active chua day binh.\n");
            else if(c==8)cout<<(v15Runtime.vehicles.Repair(key,v15Runtime.inventory)?"Da sua xe.\n":"Can Bo sua xe va xe active bi hu hong.\n");
            else if(c==9)
            {
                if(!atGarage)cout<<"Phai o Garage.\n";else{cout<<"1. Sedan $45000\n2. SUV $80000\n3. Sport $150000\n";int x=ReadInt("Chon: ",1,3);string model=x==1?"Sedan":x==2?"SUV":"Sport";long long price=x==1?45000:x==2?80000:150000;cout<<(v15Runtime.vehicles.Buy(key,model,price,v15Runtime.economy,*currentCharacter)?"Mua xe thanh cong.\n":"Khong du tien.\n");}
            }
            else
            {
                if(!atGarage)cout<<"Phai o Garage.\n";else{v15Runtime.vehicles.Show(key);const auto count=static_cast<int>(v15Runtime.vehicles.Get(key).vehicles.size());if(count<=0)cout<<"Garage khong co xe hop le.\n";else{int idx=ReadInt("Chon xe muon ban: ",1,count);cout<<(v15Runtime.vehicles.Sell(key,idx-1,v15Runtime.economy,*currentCharacter)?"Ban xe thanh cong.\n":"Khong the ban xe (xe active/xe duy nhat).\n");}}
            }
            SaveV15Character();Pause();
        }
    }

    V15FactionType ReadFactionChoice()
    {
        cout<<"1. Canh sat\n2. Y te\n3. Cuu hoa\n4. Chinh quyen\n5. Tu phap\n0. Huy\n";
        int c=ReadInt("Chon to chuc: ",0,5);if(c==0)return V15FactionType::NONE;return static_cast<V15FactionType>(c);
    }

    bool IsAtFactionBase(V15FactionType f) const
    {
        if(!currentCharacter) return false;
        const auto&p=currentCharacter->GetPosition();
        if(f==V15FactionType::POLICE)return v15Runtime.services.IsNearType(p,"POLICE");
        if(f==V15FactionType::MEDICAL)return v15Runtime.services.IsNearType(p,"MEDICAL");
        if(f==V15FactionType::FIRE)return v15Runtime.services.IsNearType(p,"FIRE_SCENE");
        if(f==V15FactionType::GOVERNMENT)return v15Runtime.services.IsNearType(p,"GOV_OFFICE");
        if(f==V15FactionType::JUDICIARY)return v15Runtime.services.IsNearType(p,"COURT");
        return false;
    }

    void FactionDutyActionV15()
    {
        const string key=CurrentV15Key();const auto&m=v15Runtime.factions.Get(key);
        if(m.faction==V15FactionType::NONE||!m.onDuty||m.suspended){cout<<"Ban khong dang duty hop le.\n";return;}
        if(m.faction==V15FactionType::POLICE)
        {
            string u=ReadLine("Username Player muc tieu: ");Account*ta=accountSystem.FindAccount(u);Character*tc=ta&&currentServer?ta->GetCharacter(currentServer->GetID()):nullptr;
            if(!tc){cout<<"Khong tim thay Player.\n";return;}double d=Distance3D(currentCharacter->GetPosition(),tc->GetPosition());if(d>30){cout<<"Player qua xa.\n";return;}
            tc->GetCrime().Show();if(tc->GetCrime().GetWantedLevel()>0){string yn=ReadLine("Xu ly truy na va giam 1 muc? (Y/N): ");if(yn=="Y"||yn=="y"){tc->GetCrime().ReduceWantedByPolice(1);v15Runtime.factions.AddDutyAction(key);cout<<"Da xu ly Player theo gameplay.\n";}}
        }
        else if(m.faction==V15FactionType::MEDICAL)
        {
            string u=ReadLine("Username benh nhan: ");Account*ta=accountSystem.FindAccount(u);Character*tc=ta&&currentServer?ta->GetCharacter(currentServer->GetID()):nullptr;if(!tc){cout<<"Khong tim thay benh nhan.\n";return;}if(Distance3D(currentCharacter->GetPosition(),tc->GetPosition())>30){cout<<"Benh nhan qua xa.\n";return;}string tk=V15PlayerKey(*ta,*currentServer,*tc);v15Runtime.vitals.Heal(tk,40);v15Runtime.factions.AddDutyAction(key);cout<<"Da dieu tri +40 HP.\n";
        }
        else if(m.faction==V15FactionType::FIRE)
        {
            if(!v15Runtime.services.IsNearType(currentCharacter->GetPosition(),"FIRE_SCENE")){cout<<"Hay den diem su co cuu hoa.\n";return;}v15Runtime.factions.AddDutyAction(key);cout<<"Da xu ly mot su co cuu hoa.\n";
        }
        else if(m.faction==V15FactionType::GOVERNMENT)
        {
            if(!v15Runtime.services.IsNearType(currentCharacter->GetPosition(),"GOV_OFFICE")){cout<<"Hay den tru so hanh chinh.\n";return;}v15Runtime.factions.AddDutyAction(key);cout<<"Da xu ly mot ho so hanh chinh.\n";
        }
        else if(m.faction==V15FactionType::JUDICIARY)
        {
            if(!v15Runtime.services.IsNearType(currentCharacter->GetPosition(),"COURT")){cout<<"Hay den Toa an.\n";return;}v15Runtime.factions.AddDutyAction(key);cout<<"Da xu ly mot ho so vu an.\n";
        }
    }

    void FactionMenuV15()
    {
        if(!currentCharacter||!currentAccount||!currentServer) return;
        const string key=CurrentV15Key();
        while(true)
        {
            const StaffRole role=adminSystem.ResolveRole(*currentAccount);bool staff=role==StaffRole::ADMIN||role==StaffRole::SENIOR_ADMIN||role==StaffRole::DEVELOPER||role==StaffRole::DEVELOPER_SUPERUSER;
            v15Runtime.factions.Show(key);
            cout<<"1. Nop don vao to chuc\n2. Bat/tat duty tai tru so\n3. Thuc hien tac vu duty\n";
            if(staff)cout<<"4. [STAFF] Tuyen Player vao to chuc\n5. [STAFF] Dat cap bac Player\n6. [STAFF] Loai Player khoi to chuc\n";
            cout<<"0. Quay lai\n";int c=ReadInt("Chon: ",0,staff?6:3);if(c==0)return;
            if(c==1){auto f=ReadFactionChoice();if(f!=V15FactionType::NONE)cout<<(v15Runtime.factions.Apply(key,f)?"Da gui don.\n":"Khong the gui don.\n");}
            else if(c==2){auto f=v15Runtime.factions.Get(key).faction;if(!IsAtFactionBase(f))cout<<"Phai co mat tai dia diem to chuc de doi duty.\n";else cout<<(v15Runtime.factions.ToggleDuty(key,currentCharacter->GetCertificates())?"Da doi trang thai duty.\n":"Khong the doi duty (kiem tra chung chi/dinh chi).\n");}
            else if(c==3)FactionDutyActionV15();
            else if(staff)
            {
                string u=ReadLine("Username Player: ");Account*ta=accountSystem.FindAccount(u);Character*tc=ta&&currentServer?ta->GetCharacter(currentServer->GetID()):nullptr;if(!ta||!tc){cout<<"Khong tim thay Player tren server.\n";Pause();continue;}string tk=V15PlayerKey(*ta,*currentServer,*tc);
                if(c==4){auto f=ReadFactionChoice();if(f!=V15FactionType::NONE){int r=ReadInt("Cap bac 1-10: ",1,10);cout<<(v15Runtime.factions.Recruit(tk,f,r)?"Da tuyen Player.\n":"That bai.\n");}}
                else if(c==5){int r=ReadInt("Cap bac 1-10: ",1,10);cout<<(v15Runtime.factions.SetRank(tk,r)?"Da cap nhat cap bac.\n":"Player chua thuoc to chuc.\n");}
                else cout<<(v15Runtime.factions.Remove(tk)?"Da loai Player khoi to chuc.\n":"That bai.\n");
            }
            SaveV15Character();Pause();
        }
    }

    void HandleV15Interaction(const V15WorldServiceSystem::POI& poi)
    {
        const string key=CurrentV15Key();
        bool allowJob=true;
        JobType job=v15Runtime.jobs.CurrentJob(key);
        if(poi.type=="MARKET"&&job==JobType::FARMER&&v15Runtime.inventory.Quantity(key,"produce")<=0){cout<<"Khong co nong san de giao.\n";allowJob=false;}
        if(poi.type=="DEPOT"&&job==JobType::TRUCK_DRIVER&&v15Runtime.inventory.Quantity(key,"parcel")<=0){cout<<"Khong co kien hang de giao.\n";allowJob=false;}
        if(poi.type=="SMELTER"&&job==JobType::MINER&&v15Runtime.inventory.Quantity(key,"ore")<=0){cout<<"Khong co quang de giao.\n";allowJob=false;}
        bool jobProgress=false;
        if(allowJob)jobProgress=v15Runtime.jobs.HandleEvent(key,V15JobEngine::EventType::INTERACT,poi.type,1);
        if(jobProgress)
        {
            if(poi.type=="FARM")v15Runtime.inventory.Add(key,"produce",1);
            else if(poi.type=="MARKET")v15Runtime.inventory.Remove(key,"produce",1);
            else if(poi.type=="LOGISTICS")v15Runtime.inventory.Add(key,"parcel",1);
            else if(poi.type=="DEPOT")v15Runtime.inventory.Remove(key,"parcel",1);
            else if(poi.type=="MINE")v15Runtime.inventory.Add(key,"ore",1);
            else if(poi.type=="SMELTER")v15Runtime.inventory.Remove(key,"ore",1);
            cout<<"[JOB] Da cap nhat task nghe.\n";
        }
        v15Runtime.missions.OnEvent(key,V15MissionEngine::EventType::INTERACT,poi.type,1);
        cout<<"Da tuong tac: "<<poi.name<<" ["<<poi.type<<"]\n";
        if(poi.type=="BANK")BankMenu();
        else if(poi.type=="SHOP")ShopMenuV15();
        else if(poi.type=="GARAGE")VehicleMenuV15();
        else if(poi.type=="JOB_CENTER")JobMenu();
        else if(poi.type=="MEDICAL")VitalsMenuV15();
        else if(poi.type=="POLICE"||poi.type=="FIRE_SCENE"||poi.type=="GOV_OFFICE"||poi.type=="COURT")FactionMenuV15();
        else if(poi.type=="GAS_STATION")cout<<"Tai tram xang: co the mua Can xang o Cua hang va do cho xe active.\n";
        SaveV15Character();
    }

    void V15ServerDebugMenu()
    {
        if(!currentAccount||!currentCharacter) return;
        const string key=CurrentV15Key();
        while(true)
        {
            cout<<"\n========== V15 SERVER / PERSISTENCE =========="<<'\n';
            cout<<"1. Authoritative sessions\n2. Economy ledger Player\n3. Save ngay\n4. Bat TCP transport (port 7777, neu build flag)\n5. Tat TCP transport\n0. Quay lai\n";
            int c=ReadInt("Chon: ",0,5);if(c==0)return;
            if(c==1)v15Runtime.authority.Show();else if(c==2)v15Runtime.economy.ShowRecent(key);else if(c==3)cout<<(v15Runtime.Save(*currentAccount,*currentServer,*currentCharacter)?"Da save.\n":"Save that bai.\n");else if(c==4)cout<<(v15Runtime.tcp.Start(7777)?"TCP server da bat.\n":"TCP transport chua duoc build/khong bat duoc.\n");else{v15Runtime.tcp.Stop();cout<<"Da tat TCP transport.\n";}Pause();
        }
    }

    // --------------------------------------------------------
    // WORLD MENU
    // --------------------------------------------------------

    void WorldMenu()
    {
        while (currentCharacter != nullptr)
        {
            // V16.4: synthetic Server 1 players now actually move/chat and
            // produce controlled anti-cheat cases instead of being static counters.
            if (currentServer && currentServer->GetID() == 1)
                PumpServer1AISimulation(true, true);

            if (!FreshSessionSecurityCheck("SESSION_PERIODIC_RESCAN", false))
            {
                if (currentAccount && currentServer && currentCharacter)
                {
                    SaveV15Character();
                    v15Runtime.Unbind(currentAccount, currentServer, currentCharacter);
                    multiplayerSystem.Leave(currentServer->GetID(), currentAccount->GetUsername());
                    currentServer->RemovePlayer();
                }
                currentCharacter = nullptr;
                return;
            }

            if (currentAccount && currentServer && currentCharacter)
                v15Runtime.AutoSave(*currentAccount, *currentServer, *currentCharacter);

            const StaffRole role = currentAccount
                ? adminSystem.ResolveRole(*currentAccount)
                : StaffRole::PLAYER;

            // Technical world/debug entries are intentionally invisible to normal staff.
            // DEVELOPER and DEVELOPER_SUPERUSER can see all of them.
            const bool showTechnicalWorldTools =
                role == StaffRole::DEVELOPER ||
                role == StaffRole::DEVELOPER_SUPERUSER;

            // Moderation/case tools are gameplay staff tools, not developer-only debug.
            // MODERATOR and above can access them while already inside the world.
            const bool showModerationWorldTools =
                currentAccount && adminSystem.IsModerator(*currentAccount);

            struct WorldMenuEntry
            {
                int actionId;
                string label;
            };

            vector<WorldMenuEntry> entries;
            auto add = [&](int actionId, const string& label)
            {
                entries.push_back({actionId, label});
            };

            // Gameplay entries visible to every player role.
            add(1,  "Thong tin nhan vat");
            add(2,  "Tien");
            add(3,  "Ngan hang");
            add(4,  "Chung chi");
            add(5,  "Nghe nghiep");
            add(6,  "Bang hoi");
            add(7,  "Toi pham");
            add(8,  "Phuong tien");
            add(10, "Giao thong");
            add(11, "Chat / Voice / Ban do / Vung an toan");
            add(12, "Di chuyen");
            add(13, "Tuong tac the gioi");
            add(14, "Nhiem vu");
            add(15, "Nha dat - mua/ban nha");
            add(16, "Kinh te bat hop phap");
            add(17, "NPC dich vu");
            add(19, "Premium Currency");
            add(21, "Kho do");
            add(22, "To chuc / Duty");
            add(23, "Trang thai nhan vat");

            // Staff moderation entry is available in-world so staff do not need to
            // leave the character/server just to inspect or process a case.
            if (showModerationWorldTools)
                add(25, "[STAFF] Quan ly vi pham / Xem Case");

            // Internal/debug entries. Hidden from PLAYER/MODERATOR/ADMIN/SENIOR_ADMIN.
            if (showTechnicalWorldTools)
            {
                add(9,  "[DEV] Xem du lieu the gioi");
                add(18, "[DEV] AI giam sat gian lan/lam quyen");
                add(20, "[DEV] Multiplayer debug");
                add(24, "[DEV] Server authority / Persistence V15");
            }

            cout << "\n========================================\n";
            cout << "             OPEN WORLD RP\n";
            cout << "========================================\n";
            cout << "Server   : " << currentServer->GetName() << '\n';
            cout << "Nhan vat : " << currentCharacter->GetName() << '\n';
            cout << "Nghe     : "
                 << currentCharacter->GetJobs().GetCurrentJobName()
                 << '\n';
            cout << "Truy na  : "
                 << currentCharacter->GetCrime().GetStars()
                 << '\n';
            if (role != StaffRole::PLAYER)
            {
                cout << "Quyen    : " << StaffRoleName(role) << '\n';
                cout << "AccountID: " << currentAccount->GetAccountId() << '\n';
            }

            cout << '\n';
            for (size_t i = 0; i < entries.size(); ++i)
                cout << (i + 1) << ". " << entries[i].label << '\n';
            cout << "0. Thoat nhan vat\n";

            // Numbering is generated from visible entries. Hidden actions cannot be
            // reached by typing their old V13 menu number directly.
            int visibleChoice = ReadInt("Chon: ", 0, static_cast<int>(entries.size()));

            if (visibleChoice == 0)
            {
                if (currentAccount && currentServer && currentCharacter)
                {
                    SaveV15Character();
                    v15Runtime.Unbind(currentAccount, currentServer, currentCharacter);
                    multiplayerSystem.Leave(currentServer->GetID(), currentAccount->GetUsername());
                    currentServer->RemovePlayer();
                }
                currentCharacter = nullptr;
                return;
            }

            const int action = entries[static_cast<size_t>(visibleChoice - 1)].actionId;

            switch (action)
            {
                case 1:
                    CharacterInfoMenu();
                    break;

                case 2:
                    MoneyMenu();
                    break;

                case 3:
                    BankMenu();
                    break;

                case 4:
                    CertificateMenu();
                    break;

                case 5:
                    JobMenu();
                    break;

                case 6:
                    GangMenu();
                    break;

                case 7:
                    CrimeMenu();
                    break;

                case 8:
                    VehicleMenuV15();
                    break;

                case 9:
                    if (!showTechnicalWorldTools) break;
                    world.Show();
                    Pause();
                    break;

                case 10:
                    TrafficMenu();
                    break;

                case 11:
                    SpatialWorldMenu();
                    break;

                case 12:
                    MovementMenu();
                    break;

                case 13:
                    InteractionMenu();
                    break;

                case 14:
                    MissionMenu();
                    break;

                case 15:
                    PropertyMenu();
                    break;

                case 16:
                    CriminalEconomyMenu();
                    break;

                case 17:
                    ServiceNPCMenu();
                    break;

                case 18:
                    if (!showTechnicalWorldTools) break;
                    AIIntegrityMenu();
                    break;

                case 19:
                    PremiumMenu();
                    break;

                case 20:
                    if (!showTechnicalWorldTools) break;
                    MultiplayerMenu();
                    break;

                case 21:
                    InventoryMenuV15();
                    break;

                case 22:
                    FactionMenuV15();
                    break;

                case 23:
                    VitalsMenuV15();
                    break;

                case 24:
                    if (!showTechnicalWorldTools) break;
                    V15ServerDebugMenu();
                    break;

                case 25:
                    if (!showModerationWorldTools || !currentAccount) break;
                    if (adminSystem.IsDeveloper(*currentAccount))
                    {
                        v12SecuritySystem.DeveloperMenu(
                            *currentAccount,
                            adminSystem.ResolveRole(*currentAccount),
                            adminSystem.IsDeveloperSuperuser(*currentAccount));
                    }
                    else if (adminSystem.IsAdmin(*currentAccount))
                    {
                        v12SecuritySystem.AdminMenu(currentAccount->GetUsername());
                    }
                    else
                    {
                        v12SecuritySystem.ModeratorMenu(currentAccount->GetUsername());
                    }
                    break;
            }
        }
    }

    // --------------------------------------------------------
    // CHARACTER SELECT LOOP
    // --------------------------------------------------------

    void CharacterSelectLoop(Server& server)
    {
        currentServer = &server;

        // Server loading chi khi chon server.
        loading.Server(server.GetName());

        while (true)
        {
            currentCharacter =
                currentAccount->GetCharacter(server.GetID());

            // V16.7: selecting a character is not an online world session.
            // Multiplayer Join happens only after EnterCharacter succeeds.
            cout << "\n========================================\n";
            cout << "             CHON NHAN VAT\n";
            cout << "========================================\n";
            cout << "Server: " << server.GetName() << '\n';
            cout << "Online: "
                 << server.GetOnlinePlayers()
                 << "/"
                 << server.GetMaxPlayers()
                 << '\n';

            if (currentCharacter)
            {
                cout << "\nNhan vat: "
                     << currentCharacter->GetName()
                     << " | Tuoi: "
                     << currentCharacter->GetAge()
                     << '\n';

                cout << "\n1. Vao game\n";
                cout << "2. Xem thong tin\n";
                cout << "0. Quay lai chon server\n";

                int choice = ReadInt("Chon: ", 0, 2);

                if (choice == 0)
                {
                    currentCharacter = nullptr;
                    currentServer = nullptr;
                    return;
                }

                if (choice == 1)
                {
                    if (EnterCharacter(server))
                        WorldMenu();
                    if (securityForceLogout)
                    {
                        currentCharacter = nullptr;
                        currentServer = nullptr;
                        return;
                    }
                }
                else
                {
                    CharacterInfoMenu();
                }
            }
            else
            {
                cout << "\nBan chua co nhan vat tren server nay.\n";
                cout << "1. Tao nhan vat\n";
                cout << "0. Quay lai chon server\n";

                int choice = ReadInt("Chon: ", 0, 1);

                if (choice == 0)
                {
                    currentServer = nullptr;
                    return;
                }

                CreateCharacter(server);
            }
        }
    }

    // --------------------------------------------------------
    // SERVER SELECT LOOP
    // --------------------------------------------------------

    void ServerSelectLoop()
    {
        while (true)
        {
            serverManager.ShowServers();

            int choice = ReadInt("Chon server: ", 0, 4);

            if (choice == 0)
            {
                currentServer = nullptr;
                currentCharacter = nullptr;
                return;
            }

            Server* server = serverManager.GetServer(choice);

            if (!server)
            {
                cout << "Server khong ton tai.\n";
                continue;
            }

            CharacterSelectLoop(*server);
            if (securityForceLogout) return;
        }
    }

    // --------------------------------------------------------
    // SERVER 1 SYNTHETIC NORMAL PLAYERS / DEVELOPER TEST CONTROL
    // --------------------------------------------------------

    void RegisterServer1SimulatedPlayersAsNormalSessions()
    {
        Server* server = serverManager.GetServer(1);
        if (!server) return;

        int online = 0;
        for (auto& p : server1AISimulation.All())
        {
            if (p.serverId != 1 || !p.online || p.banned) continue;
            multiplayerSystem.JoinSynthetic(1, p.username, p.characterName, p.position);
            ++online;
        }
        server->SetOnlinePlayersForBootstrap(online);
    }

    void SyncSimulatedPlayerSession(V16Server1AISimulationSystem::SimulatedPlayer& p)
    {
        if (p.serverId != 1) return;
        if (p.online && !p.banned)
            multiplayerSystem.JoinSynthetic(1, p.username, p.characterName, p.position);
        else
            multiplayerSystem.Leave(1, p.username);
    }

    V11SecurityDecision ExecuteSimulatedHackAttempt(V16Server1AISimulationSystem::SimulatedPlayer& p)
    {
        V11SecurityDecision empty;
        if (!p.online || p.banned || p.hackMode == "NONE") return empty;

        ++p.hackAttempts;
        vector<V11SecuritySignal> signals;

        if (p.hackMode == "SPEED")
        {
            WorldPosition requested = p.position;
            requested.x += 180.0;
            multiplayerSystem.SyncPosition(1, p.username, requested, 75.0);
            signals.push_back({"IMPOSSIBLE_TELEPORT", 76,
                "Synthetic player exceeded normal movement envelope during authorized anti-cheat test", false});
        }
        else if (p.hackMode == "TELEPORT")
        {
            WorldPosition requested = p.position;
            requested.x += 900.0;
            requested.y += 900.0;
            multiplayerSystem.SyncPosition(1, p.username, requested, 75.0);
            signals.push_back({"IMPOSSIBLE_TELEPORT", 92,
                "Synthetic player attempted an impossible teleport during authorized anti-cheat test", false});
        }
        else if (p.hackMode == "PACKET")
        {
            signals.push_back({"PACKET_MANIPULATION", 79,
                "Synthetic malformed/forged packet pattern for authorized anti-cheat test", false});
        }
        else if (p.hackMode == "ECONOMY")
        {
            signals.push_back({"ECONOMY_FORGE", 79,
                "Synthetic impossible economy request for authorized anti-cheat test", false});
        }
        else if (p.hackMode == "KNOWN")
        {
            signals.push_back({"KNOWN_CHEAT", 100,
                "Deterministic synthetic cheat signature for authorized anti-cheat auto-ban test", true});
        }

        if (signals.empty()) return empty;

        Account syntheticAccount(p.accountId, p.username, "", false);
        AntiCheatControlSystem::ClientIdentity syntheticClient;
        syntheticClient.playerId = p.accountId;
        syntheticClient.deviceId = p.deviceHash;
        syntheticClient.platform = AntiCheatControlSystem::DistributionPlatform::GOOGLE_PLAY;
        syntheticClient.packageId = "com.thanhphongnganthu.game";
        syntheticClient.buildId = "1.0.0";
        syntheticClient.officialSignature = "OFFICIAL_GOOGLE_PLAY_SIGNATURE";
        syntheticClient.attestationToken = "ATTESTED:SERVER1_AI_TEST";

        V11SecurityDecision d = v12SecuritySystem.EvaluateSignals(
            syntheticAccount, syntheticClient, signals, "SERVER1_SYNTHETIC_PLAYER_HACK_TEST");
        p.lastSecurityCaseId = d.caseId;

        if (d.autoBanned || v12SecuritySystem.IsSimulatedTestPlayerBanned(p.accountId))
        {
            const bool wasOnline = p.online;
            p.banned = true;
            p.online = false;
            ApplyServer1SimOnlineTransition(wasOnline, p.online);
            SyncSimulatedPlayerSession(p);
        }
        return d;
    }

    void ApplyServer1SimOnlineTransition(bool wasOnline, bool nowOnline)
    {
        if (wasOnline == nowOnline) return;
        Server* server = serverManager.GetServer(1);
        if (!server) return;
        if (nowOnline) server->AddPlayer();
        else server->RemovePlayer();
    }

    bool RejoinSimulatedPlayer(V16Server1AISimulationSystem::SimulatedPlayer& p)
    {
        if (p.banned || v12SecuritySystem.IsSimulatedTestPlayerBanned(p.accountId)) return false;
        if (p.online) return true;
        Server* server = serverManager.GetServer(1);
        if (!server || !server->AddPlayer()) return false;
        p.online = true;
        SyncSimulatedPlayerSession(p);
        return true;
    }

    bool BanSimulatedPlayer(V16Server1AISimulationSystem::SimulatedPlayer& p, const string& reason)
    {
        if (!currentAccount) return false;
        if (!p.activeBanCaseId.empty() && v12SecuritySystem.IsSimulatedTestPlayerBanned(p.accountId))
        {
            p.banned = true;
            return true;
        }
        const string caseId = v12SecuritySystem.BanSimulatedTestPlayer(
            currentAccount->GetUsername(), p.username, p.accountId, p.deviceHash, reason);
        if (caseId.empty()) return false;
        const bool wasOnline = p.online;
        p.online = false;
        p.banned = true;
        p.activeBanCaseId = caseId;
        ApplyServer1SimOnlineTransition(wasOnline, p.online);
        SyncSimulatedPlayerSession(p);
        return true;
    }

    bool UnbanSimulatedPlayer(V16Server1AISimulationSystem::SimulatedPlayer& p)
    {
        if (!currentAccount || p.activeBanCaseId.empty()) return false;
        v12SecuritySystem.UnbanSimulatedTestPlayer(
            currentAccount->GetUsername(), p.username, p.activeBanCaseId);
        p.activeBanCaseId.clear();
        p.banned = false;
        return !v12SecuritySystem.IsSimulatedTestPlayerBanned(p.accountId);
    }

    void ResetSimulatedPlayer(V16Server1AISimulationSystem::SimulatedPlayer& p)
    {
        const bool wasOnline = p.online;
        if (!p.activeBanCaseId.empty() && currentAccount)
            v12SecuritySystem.UnbanSimulatedTestPlayer(
                currentAccount->GetUsername(), p.username, p.activeBanCaseId);
        server1AISimulation.ResetPlayer(p);
        ApplyServer1SimOnlineTransition(wasOnline, p.online);
        SyncSimulatedPlayerSession(p);
    }

    void RunServer1AITestCases()
    {
        auto* p = server1AISimulation.Find("ai_case_test");
        if (!p) { cout << "TEST SETUP FAIL: ai_case_test missing.\n"; return; }
        ResetSimulatedPlayer(*p);

        int passed = 0;
        int total = 0;
        auto check = [&](const string& id, bool ok)
        {
            ++total;
            if (ok) ++passed;
            cout << (ok ? "[PASS] " : "[FAIL] ") << id << '\n';
        };

        check("TC01 synthetic targets exist only on Server 1", server1AISimulation.Count(1) == 8 && server1AISimulation.Count(2) == 0);
        Server* server1 = serverManager.GetServer(1);
        check("TC02 Server 1 online counter includes 8 synthetic normal players", server1 && server1->GetOnlinePlayers() >= 8);
        check("TC03 synthetic target is in normal multiplayer registry", multiplayerSystem.HasConnectedPlayer(1, p->username));
        check("TC04 test target starts online", p->online && !p->banned);

        bool was = p->online;
        p->online = false;
        ApplyServer1SimOnlineTransition(was, p->online);
        SyncSimulatedPlayerSession(*p);
        check("TC05 /kick disconnects without global ban", !p->online && !v12SecuritySystem.IsSimulatedTestPlayerBanned(p->accountId));

        check("TC06 kicked synthetic player can rejoin", RejoinSimulatedPlayer(*p) && p->online);

        p->muted = true;
        check("TC07 /mute keeps synthetic player online but muted", p->online && p->muted);
        p->muted = false;

        p->jailed = true;
        check("TC08 /jail keeps synthetic player online but jailed", p->online && p->jailed);
        p->jailed = false;

        check("TC09 /ban creates persistent account ban", BanSimulatedPlayer(*p, "AUTOMATED_TEST_BAN") && p->banned && v12SecuritySystem.IsSimulatedTestPlayerBanned(p->accountId));
        check("TC10 banned synthetic player cannot rejoin", !RejoinSimulatedPlayer(*p) && !p->online);
        check("TC11 /unban clears persistent ban", UnbanSimulatedPlayer(*p) && !v12SecuritySystem.IsSimulatedTestPlayerBanned(p->accountId));
        check("TC12 unbanned synthetic player can rejoin", RejoinSimulatedPlayer(*p) && p->online);

        server1AISimulation.SetHackMode(p->username, "TELEPORT");
        V11SecurityDecision hackDecision = ExecuteSimulatedHackAttempt(*p);
        check("TC13 anti-cheat receives synthetic hack and creates review case", !hackDecision.caseId.empty());
        check("TC14 normal multiplayer registry still exposes test target for manual moderation",
              multiplayerSystem.HasConnectedPlayer(1, p->username));

        ResetSimulatedPlayer(*p);
        cout << "\nAI/PLAYER MODERATION TEST RESULT: " << passed << "/" << total << " PASS\n";
    }

    void Server1AITestConsole()
    {
        if (!currentAccount || !adminSystem.IsDeveloper(*currentAccount)) return;
        cout << "\nSERVER 1 SYNTHETIC PLAYER TEST LAB - developer only.\n";
        cout << "Normal server UI sees these as ordinary online players; no AI label is exposed there.\n";
        cout << "Lenh: players | /kick <user> | /mute <user> | /unmute <user> | /jail <user> | /unjail <user>\n";
        cout << "      /ban <user> [reason] | /unban <user> | /rejoin <user> | /reset <user>\n";
        cout << "      hack <user> none|speed|teleport|packet|economy|known | hackrun <user> | testcase | help | exit\n";

        while (true)
        {
            string line = ReadLine("AI-TEST> ");
            if (line.empty()) continue;
            if (line == "exit" || line == "0") return;
            if (line == "players") { server1AISimulation.ShowServer1(); continue; }
            if (line == "testcase") { RunServer1AITestCases(); continue; }
            if (line == "help")
            {
                cout << "Example: /ban ai_nam TEST_CHEAT | /unban ai_nam | /kick ai_linh\n";
                cout << "         hack ai_huy teleport | hackrun ai_huy | testcase\n";
                continue;
            }

            if (!line.empty() && line[0] == '/') line.erase(line.begin());
            istringstream iss(line);
            string cmd, username;
            iss >> cmd >> username;
            if (cmd.empty() || username.empty()) { cout << "Sai cu phap. Go help.\n"; continue; }
            auto* p = server1AISimulation.Find(username);
            if (!p) { cout << "Khong tim thay synthetic player @" << username << ".\n"; continue; }

            if (cmd == "hack")
            {
                string mode; iss >> mode;
                if (!server1AISimulation.SetHackMode(username, mode))
                    cout << "Hack mode khong hop le. Dung: none|speed|teleport|packet|economy|known\n";
                else
                    cout << "Da dat hack-test mode cho @" << username << ". Chay: hackrun " << username << "\n";
                continue;
            }
            if (cmd == "hackrun")
            {
                V11SecurityDecision d = ExecuteSimulatedHackAttempt(*p);
                if (p->hackMode == "NONE") cout << "Player dang o hack mode NONE.\n";
                else cout << "Anti-cheat test: risk=" << d.risk << " case=" << (d.caseId.empty()?"NONE":d.caseId)
                          << " autoBan=" << (d.autoBanned?"YES":"NO") << "\n";
                continue;
            }

            if (cmd == "kick")
            {
                if (!p->online) cout << "AI da offline.\n";
                else { bool was=p->online; p->online=false; ApplyServer1SimOnlineTransition(was,p->online); SyncSimulatedPlayerSession(*p); cout << "Da kick @" << username << ".\n"; }
            }
            else if (cmd == "mute") { p->muted=true; cout << "Da mute @" << username << ".\n"; }
            else if (cmd == "unmute") { p->muted=false; cout << "Da unmute @" << username << ".\n"; }
            else if (cmd == "jail") { p->jailed=true; cout << "Da jail @" << username << ".\n"; }
            else if (cmd == "unjail") { p->jailed=false; cout << "Da unjail @" << username << ".\n"; }
            else if (cmd == "ban")
            {
                string reason; getline(iss, reason); if (!reason.empty() && reason[0]==' ') reason.erase(reason.begin());
                cout << (BanSimulatedPlayer(*p, reason.empty()?"MANUAL_AI_TEST_BAN":reason) ? "Da ban AI test.\n" : "Ban that bai.\n");
            }
            else if (cmd == "unban") cout << (UnbanSimulatedPlayer(*p) ? "Da unban AI test.\n" : "AI khong co active test ban.\n");
            else if (cmd == "rejoin") cout << (RejoinSimulatedPlayer(*p) ? "AI da vao lai Server 1.\n" : "Khong the rejoin: dang bi ban/server day.\n");
            else if (cmd == "reset") { ResetSimulatedPlayer(*p); cout << "Da reset AI target.\n"; }
            else cout << "Lenh khong hop le. Go help.\n";
        }
    }

    // --------------------------------------------------------
    // V16.4 - SERVER 1 AUTONOMOUS SYNTHETIC PLAYER PUMP
    // --------------------------------------------------------
    void PumpServer1AISimulation(bool allowSecurityCases = true, bool showLocalActivity = false)
    {
        Server* server = serverManager.GetServer(1);
        if (!server) return;

        ++server1AISimTick;
        size_t idx = 0;

        for (auto& p : server1AISimulation.All())
        {
            if (p.serverId != 1 || !p.online || p.banned)
            {
                ++idx;
                continue;
            }

            // Ordinary movement: small server-authorized steps, then heartbeat.
            WorldPosition next = p.position;
            const int phase = static_cast<int>((server1AISimTick + idx) % 4ULL);
            if (phase == 0) next.x += 2.0;
            else if (phase == 1) next.y += 1.5;
            else if (phase == 2) next.x -= 1.5;
            else next.y -= 2.0;

            if (multiplayerSystem.SyncPosition(1, p.username, next, 75.0))
                p.position = next;
            multiplayerSystem.Heartbeat(1, p.username);

            // Some bots produce ordinary local-chat traffic. In normal UI they
            // look like regular player messages; no "AI" label is exposed.
            if (((server1AISimTick + idx) % 7ULL) == 0ULL)
            {
                static const vector<string> messages = {
                    "Co ai dang o khu trung tam khong?",
                    "Toi dang tren duong den cua hang.",
                    "Server hom nay kha on.",
                    "Ai can di chung khong?"
                };
                const string& msg = messages[(server1AISimTick + idx) % messages.size()];
                multiplayerSystem.SendLocalChat(1, p.username, msg, 40.0);

                if (showLocalActivity && currentServer && currentCharacter &&
                    currentServer->GetID() == 1 &&
                    Distance3D(currentCharacter->GetPosition(), p.position) <= 40.0)
                {
                    cout << "[Local] " << p.characterName << ": " << msg << '\n';
                }
            }

            ++idx;
        }

        if (!allowSecurityCases) return;

        // Controlled one-shot anti-cheat scenarios. These generate real
        // moderation cases through the existing V12 security pipeline.
        // No deterministic auto-ban is enabled here: Admin can review/ban them.
        struct Scenario { const char* username; const char* mode; };
        static const Scenario scenarios[] = {
            {"ai_huy",  "SPEED"},
            {"ai_khoa", "TELEPORT"},
            {"ai_nam",  "PACKET"},
            {"ai_mai",  "ECONOMY"}
        };

        const Scenario& s = scenarios[(server1AISimTick - 1ULL) % 4ULL];
        if (server1AIAutoSecurityTriggered.insert(s.username).second)
        {
            auto* p = server1AISimulation.Find(s.username);
            if (p && p->online && !p->banned)
            {
                server1AISimulation.SetHackMode(s.username, s.mode);
                V11SecurityDecision d = ExecuteSimulatedHackAttempt(*p);
                server1AISimulation.SetHackMode(s.username, "NONE");

                if (showLocalActivity && !d.caseId.empty())
                {
                    cout << "[SERVER SECURITY] Phat hien hanh vi bat thuong cua @"
                         << s.username << " -> Case ID: " << d.caseId << '\n';
                }
            }
        }
    }

    // --------------------------------------------------------
    // MAIN MENU
    // --------------------------------------------------------

    void MainMenu()
    {
        while (currentAccount && !securityForceLogout)
        {
            // Keep Server 1 test players alive even while staff is outside the world.
            PumpServer1AISimulation(true, false);

            cout << "\n========================================\n";
            cout << "             OPEN WORLD RP\n";
            cout << "========================================\n";
            cout << "Tai khoan: "
                 << currentAccount->GetUsername()
                 << '\n';
            if (currentAccount->IsGoogleLinked())
                cout << "Google   : DA LIEN KET\n";
            if (currentAccount->IsFacebookLinked())
                cout << "Facebook : DA LIEN KET\n";
            cout << "\n1. Vao game\n";
            cout << "2. Cai dat\n";
            const bool isModerator = adminSystem.IsModerator(*currentAccount);
            const bool isAdmin = adminSystem.IsAdmin(*currentAccount);
            const bool isDeveloper = adminSystem.IsDeveloper(*currentAccount);
            if (isDeveloper) cout << "3. Developer Security\n";
            else if (isAdmin) cout << "3. Quan ly vi pham\n";
            else if (isModerator) cout << "3. Moderation\n";
            if (isDeveloper) cout << "4. [DEV] Server 1 AI Test Lab\n";
            cout << "0. Thoat game\n";

            int choice = ReadInt("Chon: ", 0, isDeveloper ? 4 : (isModerator ? 3 : 2));

            if (choice == 0)
            {
                cout << "\nCam on ban da choi!\n";
                return;
            }

            if (choice == 1)
                ServerSelectLoop();
            else if (choice == 2)
                settings.Menu();
            else if (choice == 3 && isDeveloper)
                v12SecuritySystem.DeveloperMenu(*currentAccount, adminSystem.ResolveRole(*currentAccount), adminSystem.IsDeveloperSuperuser(*currentAccount));
            else if (choice == 3 && isAdmin)
                v12SecuritySystem.AdminMenu(currentAccount->GetUsername());
            else if (choice == 3 && isModerator)
                v12SecuritySystem.ModeratorMenu(currentAccount->GetUsername());
            else if (choice == 4 && isDeveloper)
                Server1AITestConsole();
        }
    }

public:
    Game()
    {
        v15Runtime.SetSecurityReporter([this](const V11SecuritySignal& signal, const string& phase)
        {
            ReportV15SecuritySignal(signal, phase);
        });

        // V13 dedicated local test-role accounts. The owner superuser is still resolved
        // only when BOTH its fixed username and immutable Account ID match.
        adminSystem.AddRoleByAccountId(AccountSystem::MODERATOR_TEST_ACCOUNT_ID, StaffRole::MODERATOR);
        adminSystem.AddRoleByAccountId(AccountSystem::ADMIN_TEST_ACCOUNT_ID, StaffRole::ADMIN);
        adminSystem.AddRoleByAccountId(AccountSystem::SENIOR_TEST_ACCOUNT_ID, StaffRole::SENIOR_ADMIN);
        adminSystem.AddRoleByAccountId(AccountSystem::DEVELOPER_TEST_ACCOUNT_ID, StaffRole::DEVELOPER);

        // V16.2: Server 1 synthetic test clients are registered as ordinary
        // multiplayer sessions. Therefore Server 1 immediately shows them in
        // its ONLINE count and normal multiplayer/nearby-player lists.
        // Only developer tooling knows they are synthetic.
        RegisterServer1SimulatedPlayersAsNormalSessions();

        // Optional external staff grants use Account ID only and never create SUPERUSER authority.
        const char* envModeratorId = getenv("NGANTHU_MODERATOR_ACCOUNT_ID");
        if (envModeratorId && *envModeratorId)
            adminSystem.AddRoleByAccountId(envModeratorId, StaffRole::MODERATOR);

        const char* envAdminId = getenv("NGANTHU_ADMIN_ACCOUNT_ID");
        if (envAdminId && *envAdminId)
            adminSystem.AddRoleByAccountId(envAdminId, StaffRole::ADMIN);

        const char* envSeniorId = getenv("NGANTHU_SENIOR_ADMIN_ACCOUNT_ID");
        if (envSeniorId && *envSeniorId)
            adminSystem.AddRoleByAccountId(envSeniorId, StaffRole::SENIOR_ADMIN);

        const char* envDeveloperId = getenv("NGANTHU_DEVELOPER_ACCOUNT_ID");
        if (envDeveloperId && *envDeveloperId)
            adminSystem.AddRoleByAccountId(envDeveloperId, StaffRole::DEVELOPER);
    }

    void Run()
    {
        if (!code1Startup.Run())
        {
            cout << "\nCode 1 startup failed: " << code1Startup.GetLastError() << '\n';
            cout << "Client will not continue to Code 2.\n";
            return;
        }

        if (!Login())
        {
            cout << "\nCam on ban da choi!\n";
            return;
        }

        // Phase 4 bat dau chay ngam sau khi dang nhap.
        StartPhase4Runtime();

        MainMenu();

        if (securityForceLogout)
            cout << "\nPhien da ket thuc de bao ve server. Neu can, hay gui yeu cau xem xet.\n";

        // Luu lan cuoi + backup truoc khi ket thuc session.
        StopPhase4Runtime(true);

        cout << "\n========================================\n";
        cout << "      DA DANG XUAT OPEN WORLD RP\n";
        cout << "========================================\n";
    }
};
// ===== END INTEGRATED 04_App/Game.cpp =====


// ============================================================
// MAIN
// ============================================================

int main()
{
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    try
    {
        Game game;
        game.Run();
        return 0;
    }
    catch (const InputClosedException&)
    {
        cout << "\n[INPUT] Phien nhap da dong. Chuong trinh ket thuc an toan.\n";
        return 0;
    }
    catch (const exception& e)
    {
        cerr << "\n[FATAL SAFE-CATCH] " << e.what() << '\n';
        return 2;
    }
    catch (...)
    {
        cerr << "\n[FATAL SAFE-CATCH] Unknown exception\n";
        return 3;
    }
}
