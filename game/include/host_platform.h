#ifndef GUARD_HOST_PLATFORM_H
#define GUARD_HOST_PLATFORM_H

// E07 platform menus (HOST_CAP_MENU, bit 5), agreed at Sync 06 (platform.md,
// SHA-256 f05bd62e...). The host offers actions; the engine draws native menus
// and host-supplied dialog text, and reports each exchange in session bytes 68-79.
// A standalone build compiles none of this.

// OFFER action bits. 1 to 4 and exchanges 2 to 4 were the account menus.
#define HOST_OFFER_TITLE_GATE  (1 << 0)
#define HOST_OFFER_NPC         (1 << 5) // needs HOST_CAP_NPCS too
#define HOST_OFFER_ALL         (HOST_OFFER_TITLE_GATE | HOST_OFFER_NPC)

enum HostExchangeAction
{
    HOST_EXCHANGE_NONE,
    HOST_EXCHANGE_TITLE,
    HOST_EXCHANGE_NPC = 5, // A on an NPC (host_npcs.h); session byte 85 says which
};

enum HostExchangeState
{
    HOST_XS_NONE,
    HOST_XS_HOST_TURN,
    HOST_XS_PLAYER_TURN, // MESSAGE, CONFIRM or INPUT on screen
    HOST_XS_WAIT,
    HOST_XS_CLOSED,
};

enum HostExchangeAnswer
{
    HOST_ANSWER_NONE,
    HOST_ANSWER_YES,     // A, YES or submit
    HOST_ANSWER_NO,      // B, NO or cancel
    HOST_ANSWER_TIMEOUT,
};

enum HostReplyKind
{
    HOST_KIND_MESSAGE = 1,
    HOST_KIND_CONFIRM,
    HOST_KIND_INPUT,
    HOST_KIND_WAIT,
    HOST_KIND_DONE,
};

enum HostDoneResult
{
    HOST_DONE_OK,
    HOST_DONE_CANCELED,
    HOST_DONE_FAILED,
};

#define HOST_REPLY_DEFAULT_NO (1 << 0) // CONFIRM only

#define HOST_OFFER_SIZE        8
#define HOST_TRAINER_ID_SIZE   8
#define HOST_IDENTITY_REPLY    16
#define HOST_PLATFORM_HEADER   12  // generation, exchangeId, step, kind, result, flags
#define HOST_PLATFORM_MIN      13  // the header and EOS
#define HOST_PLATFORM_MAX      212
#define HOST_PLATFORM_TEXT     (HOST_PLATFORM_MAX - HOST_PLATFORM_HEADER)
#define HOST_PLATFORM_REPLY    12  // generation, exchangeId, step, state, pad[2]

// VBlank-counted, so pacing does not change them.
#define HOST_IDLE_VBLANKS (10 * 60)
#define HOST_CAP_VBLANKS  (120 * 60)

// Dialog outcomes for the screens that run an exchange.
enum HostDialogResult
{
    HOST_DIALOG_RUNNING,
    HOST_DIALOG_OK,       // DONE ok
    HOST_DIALOG_FAILED,   // DONE canceled or failed, or a timeout after its message
};

#if HOST_INTERFACE || TESTING
struct HostExchangeSnapshot
{
    u32 generation, exchangeId;
    u8 action, step, state, answer;
};

void HostPlatform_Init(void);
u32 HostPlatform_Command(u16 id, u16 len, const u8 *payload, u8 *reply, u16 *replyLen, u32 caps);
void HostPlatform_Tick(u32 caps);
void HostPlatform_Snapshot(struct HostExchangeSnapshot *out);
void HostPlatform_SnapshotIdentity(void); // after the boot save load (intro.c)

bool32 HostPlatform_Enabled(void);           // COMMANDS | MENU set by the host
bool32 HostPlatform_Offered(u32 offerBits);  // enabled, offered and any of these bits
bool32 HostPlatform_ConsumeTrainerId(u32 *otId);
bool32 HostPlatform_Open(u32 action);
void HostPlatform_Answer(u32 answer);

// Screens.
enum HostTitleMode { HOST_TITLE_NATIVE, HOST_TITLE_IGNORE, HOST_TITLE_GATE };
u32 HostPlatform_TitleMode(void);
void CB2_HostTitleGate(void);           // after Press Start opened the TITLE exchange
void HostDialog_Begin(void);            // in a screen with the standard message box on window 0
u32 HostDialog_Run(void);               // enum HostDialogResult

#if TESTING
// The menus on screen, once they read input; 0 rows before that.
void MainMenu_TestReset(void);
u32 MainMenu_TestRows(u32 *cursor);
u32 StartMenu_TestRows(const u8 **rows, u32 *cursor);
#endif
#endif

#endif // GUARD_HOST_PLATFORM_H
