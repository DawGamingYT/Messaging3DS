#include <3ds.h>
#include <citro2d.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <malloc.h>
#include <errno.h>
#include <fcntl.h>
#include <unistd.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <netdb.h>

#define SOC_ALIGN       0x1000
#define SOC_BUFFERSIZE  0x100000
#define MAX_LOGS        11
#define MAX_LINE        76

static u32 *SOC_buffer = NULL;
int sock = -1;
bool connected = false;

char serverHost[64] = "irc.libera.chat";
char channel[32]    = "#messaging3ds";
char nick[24]       = "User3DS";

char logs[MAX_LOGS][MAX_LINE];
u32  logCols[MAX_LOGS];
char rxBuf[1024];
int  rxLen = 0;

void addLog(const char* text, u32 col) {
    for (int i = 0; i < MAX_LOGS - 1; i++) {
        memcpy(logs[i], logs[i + 1], MAX_LINE);
        logCols[i] = logCols[i + 1];
    }
    strncpy(logs[MAX_LOGS - 1], text, MAX_LINE - 1);
    logs[MAX_LOGS - 1][MAX_LINE - 1] = '\0';
    logCols[MAX_LOGS - 1] = col;
}

void sendRaw(const char* cmd) {
    if (sock < 0) return;
    char out[600];
    snprintf(out, sizeof(out), "%s\r\n", cmd);
    send(sock, out, strlen(out), 0);
}

void disconnectIRC(void) {
    if (sock >= 0) {
        sendRaw("QUIT :Leaving Messaging3DS");
        close(sock);
        sock = -1;
    }
    connected = false;
    rxLen = 0;
}
void connectIRC(void) {
    disconnectIRC();
    addLog("Connecting to irc.libera.chat...", C2D_Color32(255, 220, 80, 255));

    struct hostent* he = gethostbyname(serverHost);
    if (!he) {
        addLog("Error: DNS failed (check Wi-Fi)", C2D_Color32(255, 90, 90, 255));
        return;
    }

    sock = socket(AF_INET, SOCK_STREAM, 0);
    if (sock < 0) {
        addLog("Error: Socket creation failed", C2D_Color32(255, 90, 90, 255));
        return;
    }

    struct sockaddr_in addr;
    memset(&addr, 0, sizeof(addr));
    addr.sin_family = AF_INET;
    addr.sin_port = htons(6667);
    memcpy(&addr.sin_addr, he->h_addr_list[0], he->h_length);

    if (connect(sock, (struct sockaddr*)&addr, sizeof(addr)) < 0) {
        addLog("Error: Connection refused", C2D_Color32(255, 90, 90, 255));
        close(sock);
        sock = -1;
        return;
    }

    int flags = fcntl(sock, F_GETFL, 0);
    fcntl(sock, F_SETFL, flags | O_NONBLOCK);

    char buf[128];
    snprintf(buf, sizeof(buf), "NICK %s", nick);
    sendRaw(buf);
    snprintf(buf, sizeof(buf), "USER %s 0 * :Messaging3DS User", nick);
    sendRaw(buf);
    snprintf(buf, sizeof(buf), "JOIN %s", channel);
    sendRaw(buf);

    connected = true;
    snprintf(buf, sizeof(buf), "Connected! Joined %s", channel);
    addLog(buf, C2D_Color32(90, 240, 140, 255));
}

void parseIRCLine(char* line) {
    if (strncmp(line, "PING ", 5) == 0) {
        char pong[128];
        snprintf(pong, sizeof(pong), "PONG %s", line + 5);
        sendRaw(pong);
        return;
    }
    char* priv = strstr(line, " PRIVMSG ");
    if (priv && line[0] == ':') {
        char sender[24] = "User";
        char* bang = strchr(line + 1, '!');
        if (bang && (bang - (line + 1)) < 23) {
            int n = bang - (line + 1);
            strncpy(sender, line + 1, n);
            sender[n] = '\0';
        }
        char* msg = strchr(priv + 9, ':');
        if (msg) {
            char formatted[MAX_LINE];
            snprintf(formatted, sizeof(formatted), "<%s> %s", sender, msg + 1);
            addLog(formatted, C2D_Color32(240, 245, 255, 255));
        }
    } else if (strstr(line, " 001 ") || strstr(line, " JOIN ")) {
        char buf[128];
        snprintf(buf, sizeof(buf), "JOIN %s", channel);
        sendRaw(buf);
    }
}

void pollNetwork(void) {
    if (!connected || sock < 0) return;
    char tmp[256];
    int n = recv(sock, tmp, sizeof(tmp) - 1, 0);
    if (n > 0) {
        for (int i = 0; i < n; i++) {
            if (tmp[i] == '\r') continue;
            if (tmp[i] == '\n') {
                rxBuf[rxLen] = '\0';
                if (rxLen > 0) parseIRCLine(rxBuf);
                rxLen = 0;
            } else if (rxLen < (int)sizeof(rxBuf) - 1) {
                rxBuf[rxLen++] = tmp[i];
            }
        }
    } else if (n == 0) {
        addLog("Disconnected from server.", C2D_Color32(255, 110, 110, 255));
        disconnectIRC();
    }
}

bool openKeyboard(const char* hint, char* outBuf, int maxLen) {
    SwkbdState swkbd;
    swkbdInit(&swkbd, SWKBD_TYPE_NORMAL, 2, maxLen - 1);
    swkbdSetHintText(&swkbd, hint);
    swkbdSetInitialText(&swkbd, outBuf);
    SwkbdButton btn = swkbdInputText(&swkbd, outBuf, maxLen);
    return (btn == SWKBD_BUTTON_CONFIRM && strlen(outBuf) > 0);
}
int main(int argc, char* argv[]) {
    gfxInitDefault();
    C3D_Init(C3D_DEFAULT_CMDBUF_SIZE);
    C2D_Init(C2D_DEFAULT_MAX_OBJECTS);
    C2D_Prepare();

    SOC_buffer = (u32*)memalign(SOC_ALIGN, SOC_BUFFERSIZE);
    if (SOC_buffer) socInit(SOC_buffer, SOC_BUFFERSIZE);

    // Pseudo aléatoire au démarrage (ex: User3DS_42)
    srand(osGetTime());
    snprintf(nick, sizeof(nick), "3DS_%02d", (int)(rand() % 100));

    for (int i = 0; i < MAX_LOGS; i++) {
        logs[i][0] = '\0';
        logCols[i] = C2D_Color32(200, 210, 225, 255);
    }
    addLog("Welcome to Messaging3DS!", C2D_Color32(95, 215, 255, 255));
    addLog("Tap CONNECT below to join chat.", C2D_Color32(190, 200, 215, 255));

    C3D_RenderTarget* top = C2D_CreateScreenTarget(GFX_TOP, GFX_LEFT);
    C3D_RenderTarget* bot = C2D_CreateScreenTarget(GFX_BOTTOM, GFX_LEFT);
    C2D_TextBuf dynBuf = C2D_TextBufNew(2048);

    u32 cTopBg  = C2D_Color32(22, 26, 36, 255);
    u32 cHeader = C2D_Color32(36, 44, 62, 255);
    u32 cBotBg  = C2D_Color32(28, 32, 46, 255);
    u32 cGreen  = C2D_Color32(34, 165, 95, 255);
    u32 cBlue   = C2D_Color32(55, 115, 210, 255);
    u32 cPurple = C2D_Color32(125, 75, 195, 255);
    u32 cOrange = C2D_Color32(215, 120, 40, 255);
    u32 cWhite  = C2D_Color32(255, 255, 255, 255);

    while (aptMainLoop()) {
        hidScanInput();
        u32 kDown = hidKeysDown();
        touchPosition touch;
        hidTouchRead(&touch);

        if (kDown & KEY_START) break;
        pollNetwork();

        if (kDown & KEY_TOUCH) {
            // Bouton 1: CONNECT (x:20..300, y:55..92)
            if (touch.px >= 20 && touch.px <= 300 && touch.py >= 55 && touch.py <= 92) {
                connectIRC();
            }
            // Bouton 2: WRITE MESSAGE (x:20..300, y:100..137)
            else if (touch.px >= 20 && touch.px <= 300 && touch.py >= 100 && touch.py <= 137) {
                char msg[128] = "";
                if (openKeyboard("Type your message...", msg, sizeof(msg))) {
                    if (connected) {
                        char cmd[200], line[MAX_LINE];
                        snprintf(cmd, sizeof(cmd), "PRIVMSG %s :%s", channel, msg);
                        sendRaw(cmd);
                        snprintf(line, sizeof(line), "<%s> %s", nick, msg);
                        addLog(line, C2D_Color32(115, 240, 175, 255));
                    } else {
                        addLog("Not connected! Tap CONNECT first.", C2D_Color32(255, 100, 100, 255));
                    }
                }
            }
            // Bouton 3: CHANGE NICK (x:20..155, y:145..182)
            else if (touch.px >= 20 && touch.px <= 155 && touch.py >= 145 && touch.py <= 182) {
                char newNick[24];
                strncpy(newNick, nick, sizeof(newNick));
                if (openKeyboard("New nickname", newNick, sizeof(newNick))) {
                    strncpy(nick, newNick, sizeof(nick) - 1);
                    if (connected) {
                        char cmd[64];
                        snprintf(cmd, sizeof(cmd), "NICK %s", nick);
                        sendRaw(cmd);
                    }
                    addLog("Nickname updated!", C2D_Color32(255, 220, 90, 255));
                }
            }
            // Bouton 4: CHANNEL (x:165..300, y:145..182)
            else if (touch.px >= 165 && touch.px <= 300 && touch.py >= 145 && touch.py <= 182) {
                char newChan[32];
                strncpy(newChan, channel, sizeof(newChan));
                if (openKeyboard("Channel (ex: #messaging3ds)", newChan, sizeof(newChan))) {
                    if (newChan[0] != '#') snprintf(channel, sizeof(channel), "#%s", newChan);
                    else strncpy(channel, newChan, sizeof(channel) - 1);
                    if (connected) {
                        char cmd[64];
                        snprintf(cmd, sizeof(cmd), "JOIN %s", channel);
                        sendRaw(cmd);
                    }
                    addLog("Switched channel!", C2D_Color32(255, 220, 90, 255));
                }
            }
        }

        C3D_FrameBegin(C3D_FRAME_SYNCDRAW);
        C2D_TextBufClear(dynBuf);

        // --- ÉCRAN DU HAUT ---
        C2D_TargetClear(top, cTopBg);
        C2D_SceneBegin(top);
        C2D_DrawRectSolid(0, 0, 0, 400, 24, cHeader);

        char topBar[80];
        snprintf(topBar, sizeof(topBar), "Messaging3DS | %s | %s", channel, connected ? "ONLINE" : "OFFLINE");
        C2D_Text tBar;
        C2D_TextParse(&tBar, dynBuf, topBar);
        C2D_TextOptimize(&tBar);
        C2D_DrawText(&tBar, C2D_WithColor, 8.0f, 5.0f, 0.5f, 0.48f, 0.48f, connected ? C2D_Color32(90,245,145,255) : C2D_Color32(255,120,120,255));

        for (int i = 0; i < MAX_LOGS; i++) {
            if (logs[i][0] == '\0') continue;
            C2D_Text tLine;
            C2D_TextParse(&tLine, dynBuf, logs[i]);
            C2D_TextOptimize(&tLine);
            C2D_DrawText(&tLine, C2D_WithColor, 8.0f, 30.0f + i * 18.5f, 0.5f, 0.45f, 0.45f, logCols[i]);
        }

        // --- ÉCRAN TACTILE DU BAS ---
        C2D_TargetClear(bot, cBotBg);
        C2D_SceneBegin(bot);

        char infoStr[80];
        snprintf(infoStr, sizeof(infoStr), "Nick: %s  |  Server: %s", nick, serverHost);
        C2D_Text tInfo, tB1, tB2, tB3, tB4, tHint;
        C2D_TextParse(&tInfo, dynBuf, infoStr);
        C2D_TextParse(&tB1, dynBuf, connected ? "RECONNECT WI-FI" : "CONNECT WI-FI");
        C2D_TextParse(&tB2, dynBuf, "WRITE MESSAGE");
        C2D_TextParse(&tB3, dynBuf, "NICKNAME");
        C2D_TextParse(&tB4, dynBuf, "CHANNEL");
        C2D_TextParse(&tHint, dynBuf, "Press START to exit");
        C2D_TextOptimize(&tInfo); C2D_TextOptimize(&tB1); C2D_TextOptimize(&tB2);
        C2D_TextOptimize(&tB3); C2D_TextOptimize(&tB4); C2D_TextOptimize(&tHint);

        C2D_DrawText(&tInfo, C2D_WithColor | C2D_AlignCenter, 160.0f, 18.0f, 0.5f, 0.46f, 0.46f, cWhite);

        C2D_DrawRectSolid(20, 55, 0, 280, 37, cGreen);
        C2D_DrawText(&tB1, C2D_WithColor | C2D_AlignCenter, 160.0f, 65.0f, 0.5f, 0.58f, 0.58f, cWhite);

        C2D_DrawRectSolid(20, 100, 0, 280, 37, cBlue);
        C2D_DrawText(&tB2, C2D_WithColor | C2D_AlignCenter, 160.0f, 110.0f, 0.5f, 0.58f, 0.58f, cWhite);

        C2D_DrawRectSolid(20, 145, 0, 135, 37, cPurple);
        C2D_DrawText(&tB3, C2D_WithColor | C2D_AlignCenter, 87.5f, 155.0f, 0.5f, 0.52f, 0.52f, cWhite);

        C2D_DrawRectSolid(165, 145, 0, 135, 37, cOrange);
        C2D_DrawText(&tB4, C2D_WithColor | C2D_AlignCenter, 232.5f, 155.0f, 0.5f, 0.52f, 0.52f, cWhite);

        C2D_DrawText(&tHint, C2D_WithColor | C2D_AlignCenter, 160.0f, 205.0f, 0.5f, 0.45f, 0.45f, C2D_Color32(160,170,190,255));

        C3D_FrameEnd(0);
    }

    disconnectIRC();
    if (SOC_buffer) { socExit(); free(SOC_buffer); }
    C2D_TextBufDelete(dynBuf);
    C2D_Fini();
    C3D_Fini();
    gfxExit();
    return 0;
}
