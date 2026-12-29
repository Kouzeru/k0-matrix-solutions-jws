#pragma once
#include <Arduino.h>
#include <string.h>
#include <math.h>

// External display, pixel & input symbols expected from pixel.h / interfaces.h:
// - display, pixel(int x, int y, int c, int d), font_load, font_text, font_width, font_drawfunc
// - font_kouzu4x5, font_kouzuNx6
// - buttonPress, BUTTON_UP, BUTTON_DW, BUTTON_OK

class CarouselTextEditor {
public:
  enum GroupId {
    GRP_AG = 0,
    GRP_HN,
    GRP_OU,
    GRP_VZ,
    GRP_NUM,
    GRP_SYM,
    GRP_ACT,
    GRP_COUNT
  };

  enum ActionItem {
    ACT_BACK = 0,   // ↩ Go back to group select (shared with in-group slot 0)
    ACT_SPACE,      // ␣ Insert space
    ACT_BKSP,       // ⌫ Backspace (auto-repeats via buttonPress)
    ACT_LEFT,       // ← Move cursor left (auto-repeats via buttonPress)
    ACT_RIGHT,      // → Move cursor right (auto-repeats via buttonPress)
    ACT_CASE,       // ⇧ Toggle Aa / aA (shared with in-group slot 1)
    ACT_CANCEL,     // ✕ Confirm Batal? dialog
    ACT_OK,         // ✓ Submit & save
    ACT_COUNT
  };

  void begin(char* buf, int maxLen, bool clearFirst = false) {
    targetBuf = buf;
    maxLength = maxLen;
    if (clearFirst && targetBuf) {
      targetBuf[0] = '\0';
    }
    int len = targetBuf ? (int)strlen(targetBuf) : 0;
    if (len > maxLength) {
      len = maxLength;
      targetBuf[len] = '\0';
    }
    cursor = len;
    viewStart = 0;

    inGroup = false;
    confirmCancel = false;
    cancelChoice = 1; // Default "Tak"
    upperCase = true;

    groupIdx = GRP_AG;
    groupAnim = groupIdx * 256.0f;
    for (int i = 0; i < GRP_COUNT; i++) {
      // Letter/symbol groups start on first char (index 2, after ↩ and ⇧)
      // Sticky action group starts on Space (index 1, after ↩)
      groupMemIdx[i] = (i == GRP_ACT) ? ACT_SPACE : 2;
    }
    itemIdx = groupMemIdx[groupIdx];
    itemAnim = itemIdx * 256.0f;

    rowTrans = 0.0f;
    rowDir = 0;
    lastAnimMillis = millis();
  }

  // Returns true when editor exits (submitted or cancelled).
  bool updateAndDraw(
    const char* label,
    bool& outSubmitted,
    bool miniMode,
    int colorMenuName,
    int colorDeselect,
    int colorSelected,
    int colorSelectd2,
    int& lastTimeAtur
  ) {
    outSubmitted = false;
    if (!targetBuf) return true;

    uint32_t now = millis();
    float dt = (now - lastAnimMillis) * 0.001f;
    if (dt > 0.1f) dt = 0.1f;
    lastAnimMillis = now;

    font_drawfunc(&pixel);

    // 1. Cancel Confirmation Dialog ("Batal? Iya / Tak")
    if (confirmCancel) {
      int colorHi = ((now % 300) < 150) ? colorSelected : colorSelectd2;
      font_load(&font_kouzuNx6);
      font_text("Batal?", 1, 1, colorMenuName);
      font_text("Iya",  2, 9, cancelChoice == 0 ? colorHi : colorDeselect);
      font_text("Tak", 18, 9, cancelChoice == 1 ? colorHi : colorDeselect);

      if (buttonPress == BUTTON_UP) {
        lastTimeAtur = now;
        cancelChoice = 0;
      }
      if (buttonPress == BUTTON_DW) {
        lastTimeAtur = now;
        cancelChoice = 1;
      }
      if (buttonPress == BUTTON_OK) {
        lastTimeAtur = now;
        if (cancelChoice == 0) {
          outSubmitted = false;
          return true;
        } else {
          confirmCancel = false;
        }
      }
      return false;
    }

    // 2. Button Navigation & Selection (hold-repeat already handled by Button::getHoldPress())
    int itemCount = getGroupItemCount(groupIdx);

    if (buttonPress == BUTTON_UP) {
      lastTimeAtur = now;
      if (!inGroup) {
        groupIdx = (groupIdx - 1 + GRP_COUNT) % GRP_COUNT;
      } else {
        itemIdx = (itemIdx - 1 + itemCount) % itemCount;
        groupMemIdx[groupIdx] = itemIdx;
      }
    }

    if (buttonPress == BUTTON_DW) {
      lastTimeAtur = now;
      if (!inGroup) {
        groupIdx = (groupIdx + 1) % GRP_COUNT;
      } else {
        itemIdx = (itemIdx + 1) % itemCount;
        groupMemIdx[groupIdx] = itemIdx;
      }
    }

    if (buttonPress == BUTTON_OK) {
      lastTimeAtur = now;
      if (!inGroup) {
        inGroup = true;
        itemIdx = groupMemIdx[groupIdx];
        itemAnim = itemIdx * 256.0f;
        rowDir = 1;
        rowTrans = 1.0f;
      } else if (groupIdx == GRP_ACT) {
        // Sticky Action Group: stays inside GRP_ACT unless ↩, ✕ (confirmed), or ✓ is chosen
        switch (itemIdx) {
          case ACT_BACK:
            exitGroupToMenu();
            break;
          case ACT_SPACE:
            insertChar(' ');
            break;
          case ACT_BKSP:
            deleteChar();
            break;
          case ACT_LEFT:
            if (cursor > 0) cursor--;
            break;
          case ACT_RIGHT: {
            int len = (int)strlen(targetBuf);
            if (cursor < len) cursor++;
            break;
          }
          case ACT_CASE:
            upperCase = !upperCase;
            break;
          case ACT_CANCEL:
            confirmCancel = true;
            cancelChoice = 1;
            return false;
          case ACT_OK:
            outSubmitted = true;
            return true;
        }
      } else {
        // Character/Symbol Group:
        // Slot 0 = ↩ (manual return), Slot 1 = ⇧ (stays in group!), Slot 2..N-1 = char (inserts & returns to group select)
        if (itemIdx == 0) {
          exitGroupToMenu();
        } else if (itemIdx == 1) {
          upperCase = !upperCase;
        } else {
          char ch = getGroupChar(groupIdx, itemIdx - 2, upperCase);
          if (ch != '\0') {
            insertChar(ch);
            exitGroupToMenu();
          }
        }
      }
    }

    // 3. Smooth Animation Interpolation
    float lerpRate = 1.0f - expf(-22.0f * dt);
    groupAnim = wrapLerp(groupAnim, groupIdx * 256.0f, GRP_COUNT * 256.0f, lerpRate);
    itemAnim  = wrapLerp(itemAnim,  itemIdx  * 256.0f, itemCount * 256.0f, lerpRate);

    if (rowTrans > 0.0f) {
      rowTrans -= dt * 7.5f;
      if (rowTrans <= 0.0f) {
        rowTrans = 0.0f;
        rowDir = 0;
      }
    }

    // 4. Render Top Row (Text Buffer Preview + Sliding Window + Blinking Cursor)
    int screenW = miniMode ? 32 : 128;
    font_load(&font_kouzu4x5);

    const int cellW = 5;
    int prefixW = 0;
    if (!miniMode && label && label[0] != '\0') {
      font_text(label, 1, 2, colorMenuName);
      prefixW = font_width(label) + 2;
    }

    int availW = screenW - prefixW - 2;
    int maxVisChars = max(1, availW / cellW);
    int len = (int)strlen(targetBuf);

    if (cursor < viewStart) {
      viewStart = cursor;
    } else if (cursor >= viewStart + maxVisChars) {
      viewStart = cursor - maxVisChars + 1;
    }
    if (viewStart < 0) viewStart = 0;

    char charStr[2] = { '\0', '\0' };
    bool cursorBlink = ((now % 600) < 350);

    for (int i = 0; i < maxVisChars; i++) {
      int idx = viewStart + i;
      int px = prefixW + 1 + i * cellW;
      if (idx < len) {
        charStr[0] = targetBuf[idx];
        font_text(charStr, px, 2, colorSelected);
        if (idx == cursor && cursorBlink) {
          display.drawFastHLine(px, 7, 4, colorSelectd2);
        }
      } else if (idx == cursor && cursorBlink) {
        font_text("_", px, 2, colorSelectd2);
      }
    }

    // 5. Render Bottom Row via Custom Vignette + Highlight (*pixel)() Callback
    s_screenW = screenW;
    s_colorDeselect = colorDeselect;
    s_colorSelected = colorSelected;
    s_colorSelectd2 = colorSelectd2;
    s_highlightHalfW = miniMode ? 7 : 12;

    font_drawfunc(&ed_pixelCarousel);

    int baseY = 9;
    if (rowTrans > 0.001f) {
      int shift = (int)roundf(8.0f * rowTrans);
      if (rowDir == 1) {
        drawCarouselRow(false, groupAnim, baseY - (8 - shift), screenW, miniMode);
        drawCarouselRow(true,  itemAnim,  baseY + shift,       screenW, miniMode);
      } else {
        drawCarouselRow(true,  itemAnim,  baseY + (8 - shift), screenW, miniMode);
        drawCarouselRow(false, groupAnim, baseY - shift,       screenW, miniMode);
      }
    } else {
      drawCarouselRow(inGroup, inGroup ? itemAnim : groupAnim, baseY, screenW, miniMode);
    }

    // Restore default pixel callback for the rest of the UI
    font_drawfunc(&pixel);
    return false;
  }

private:
  char* targetBuf = nullptr;
  int maxLength = 32;
  int cursor = 0;
  int viewStart = 0;

  bool inGroup = false;
  bool confirmCancel = false;
  int cancelChoice = 1;
  bool upperCase = true;

  int groupIdx = 0;
  float groupAnim = 0.0f;
  int groupMemIdx[GRP_COUNT] = { 2, 2, 2, 2, 2, 2, 1 };

  int itemIdx = 2;
  float itemAnim = 512.0f;

  float rowTrans = 0.0f;
  int rowDir = 0; // +1 = scroll down into group, -1 = scroll up back to groups
  uint32_t lastAnimMillis = 0;

  // Shared context for static (*pixel)(int x, int y, int c, int d) callback
  static inline int s_screenW = 32;
  static inline int s_colorDeselect = 0x2020;
  static inline int s_colorSelected = 0xFFFF;
  static inline int s_colorSelectd2 = 0xFF00;
  static inline int s_highlightHalfW = 7;

  // Custom pixel shader for the carousel row:
  // 1. Clips strictly to carousel band (y in [8..15], x in [0..s_screenW-1])
  // 2. Applies horizontal edge vignette fade (like pixelvignet)
  // 3. Smoothly transitions color & alpha toward center highlight without drawing an opaque background
  static void ed_pixelCarousel(int x, int y, int c, int d = 255) {
    if (x < 0 || x >= s_screenW || y < 8 || y >= 16) return;

    int cx = s_screenW >> 1;
    int dist = abs(x - cx);

    // Vignette attenuation near left/right edges
    int edgeZone = (s_screenW <= 32) ? 7 : 18;
    int edgeDist = min(x + 1, s_screenW - x);
    if (edgeDist < edgeZone) {
      d = (d * edgeDist) / edgeZone;
    }
    if (d <= 0) return;

    // Center highlight modulation: smoothly blend glyph color toward s_colorSelected in center band
    // (Unless caller explicitly passed s_colorSelectd2, e.g. lowercase shift indicator)
    if (c != s_colorSelectd2) {
      if (dist <= s_highlightHalfW) {
        // Blend weight 255 at center -> 0 at edge of highlight band
        int w = 255 - ((dist * 255) / (s_highlightHalfW + 1));
        int r0 = (c >> 8) & 0xFF, g0 = c & 0xFF;
        int r1 = (s_colorSelected >> 8) & 0xFF, g1 = s_colorSelected & 0xFF;
        int r = r0 + (((r1 - r0) * w) >> 8);
        int g = g0 + (((g1 - g0) * w) >> 8);
        c = (r << 8) | g;
        // Boost center opacity slightly while keeping non-center glyphs softer
        int targetD = 150 + ((105 * w) >> 8);
        d = (d * targetD) >> 8;
      } else {
        c = s_colorDeselect;
        d = (d * 150) >> 8;
      }
    }

    pixel(x, y, c, d);
  }

  void exitGroupToMenu() {
    inGroup = false;
    rowDir = -1;
    rowTrans = 1.0f;
  }

  void insertChar(char c) {
    int len = (int)strlen(targetBuf);
    if (len < maxLength) {
      memmove(&targetBuf[cursor + 1], &targetBuf[cursor], len - cursor + 1);
      targetBuf[cursor++] = c;
    }
  }

  void deleteChar() {
    int len = (int)strlen(targetBuf);
    if (cursor > 0 && len > 0) {
      memmove(&targetBuf[cursor - 1], &targetBuf[cursor], len - cursor + 1);
      cursor--;
    }
  }

  static float wrapLerp(float cur, float target, float period, float alpha) {
    float diff = target - cur;
    if (diff >  period * 0.5f) diff -= period;
    if (diff < -period * 0.5f) diff += period;
    cur += diff * alpha;
    while (cur < 0.0f)    cur += period;
    while (cur >= period) cur -= period;
    return cur;
  }

  int getGroupItemCount(int grp) const {
    switch (grp) {
      case GRP_AG:  return 2 + 7;
      case GRP_HN:  return 2 + 7;
      case GRP_OU:  return 2 + 7;
      case GRP_VZ:  return 2 + 5;
      case GRP_NUM: return 2 + 10;
      case GRP_SYM: return 2 + (int)strlen(getSymbols());
      case GRP_ACT: return ACT_COUNT;
      default:      return 1;
    }
  }

  static const char* getSymbols() {
    return ".,!?-_:;/()@#$%&*+='\"<>[]\\^`{|}~";
  }

  char getGroupChar(int grp, int charOffset, bool isUpper) const {
    char base = 0;
    if (grp == GRP_AG && charOffset < 7) base = 'A' + charOffset;
    else if (grp == GRP_HN && charOffset < 7) base = 'H' + charOffset;
    else if (grp == GRP_OU && charOffset < 7) base = 'O' + charOffset;
    else if (grp == GRP_VZ && charOffset < 5) base = 'V' + charOffset;
    else if (grp == GRP_NUM && charOffset < 10) return '0' + charOffset;
    else if (grp == GRP_SYM) {
      const char* syms = getSymbols();
      int len = strlen(syms);
      if (charOffset >= 0 && charOffset < len) return syms[charOffset];
    }

    if (base >= 'A' && base <= 'Z') {
      return isUpper ? base : (base + ('a' - 'A'));
    }
    return '\0';
  }

  // Returns action icon code ('B',' ','D','<','>','S','X','K') or 0 if normal text
  char resolveActionCode(bool isItemRow, int idx) const {
    int act = -1;
    if (!isItemRow) {
      if (idx == GRP_ACT) act = ACT_BACK; // ↩ icon represents sticky action group
    } else if (groupIdx == GRP_ACT) {
      act = idx;
    } else {
      if (idx == 0) act = ACT_BACK; // ↩ go back to group select
      if (idx == 1) act = ACT_CASE; // ⇧ inline case toggle
    }

    switch (act) {
      case ACT_BACK:   return 'B';
      case ACT_SPACE:  return ' ';
      case ACT_BKSP:   return 'D';
      case ACT_LEFT:   return '<';
      case ACT_RIGHT:  return '>';
      case ACT_CASE:   return 'S';
      case ACT_CANCEL: return 'X';
      case ACT_OK:     return 'K';
      default:         return 0;
    }
  }

  static void ed_drawActionIcon(char code, int16_t cx, int16_t topY, int c, int d) {
    static const uint8_t ICO_BACK[5]  = { 0b00100, 0b01110, 0b10101, 0b00100, 0b00110 }; // ↩
    static const uint8_t ICO_SPACE[5] = { 0b00000, 0b00000, 0b00000, 0b10001, 0b11111 }; // ␣
    static const uint8_t ICO_SHIFT[5] = { 0b00100, 0b01110, 0b11111, 0b00100, 0b00100 }; // ⇧
    static const uint8_t ICO_DEL[5]   = { 0b01111, 0b11010, 0b10100, 0b11010, 0b01111 }; // ⌫
    static const uint8_t ICO_LEFT[5]  = { 0b00100, 0b01100, 0b11111, 0b01100, 0b00100 }; // ←
    static const uint8_t ICO_RIGHT[5] = { 0b00100, 0b00110, 0b11111, 0b00110, 0b00100 }; // →
    static const uint8_t ICO_CLR[5]   = { 0b10001, 0b01010, 0b00100, 0b01010, 0b10001 }; // ✕ (Batal)
    static const uint8_t ICO_OK[5]    = { 0b00001, 0b00010, 0b10100, 0b01000, 0b00000 }; // ✓

    const uint8_t* bmp = nullptr;
    switch (code) {
      case 'B': bmp = ICO_BACK;  break;
      case ' ': bmp = ICO_SPACE; break;
      case 'S': bmp = ICO_SHIFT; break;
      case 'D': bmp = ICO_DEL;   break;
      case '<': bmp = ICO_LEFT;  break;
      case '>': bmp = ICO_RIGHT; break;
      case 'X': bmp = ICO_CLR;   break;
      case 'K': bmp = ICO_OK;    break;
      default:  return;
    }

    int16_t leftX = cx - 2; // Center 5px-wide icon on cx
    for (int row = 0; row < 5; row++) {
      uint8_t bits = bmp[row];
      for (int col = 0; col < 5; col++) {
        if (bits & (1 << (4 - col))) {
          ed_pixelCarousel(leftX + col, topY + row, c, d);
        }
      }
    }
  }

  void getGroupLabel(int grp, bool miniMode, bool isUpper, char* out, size_t outSize) const {
    if (miniMode) {
      switch (grp) {
        case GRP_AG:  snprintf(out, outSize, isUpper ? "AG" : "ag"); break;
        case GRP_HN:  snprintf(out, outSize, isUpper ? "HN" : "hn"); break;
        case GRP_OU:  snprintf(out, outSize, isUpper ? "OU" : "ou"); break;
        case GRP_VZ:  snprintf(out, outSize, isUpper ? "VZ" : "vz"); break;
        case GRP_NUM: snprintf(out, outSize, "09"); break;
        case GRP_SYM: snprintf(out, outSize, "?!"); break;
        default:      out[0] = '\0'; break;
      }
    } else {
      switch (grp) {
        case GRP_AG:  snprintf(out, outSize, isUpper ? "A-G" : "a-g"); break;
        case GRP_HN:  snprintf(out, outSize, isUpper ? "H-N" : "h-n"); break;
        case GRP_OU:  snprintf(out, outSize, isUpper ? "O-U" : "o-u"); break;
        case GRP_VZ:  snprintf(out, outSize, isUpper ? "V-Z" : "v-z"); break;
        case GRP_NUM: snprintf(out, outSize, "0-9"); break;
        case GRP_SYM: snprintf(out, outSize, "SYM"); break;
        default:      out[0] = '\0'; break;
      }
    }
  }

void drawCarouselRow(
    bool isItemRow,
    float animPos,
    int yPos,
    int screenW,
    bool miniMode
  ) {
    if (yPos <= -6 || yPos >= 16) return;

    int total = isItemRow ? getGroupItemCount(groupIdx) : GRP_COUNT;
    int centerIdx = ((int)roundf(animPos / 256.0f)) % total;
    if (centerIdx < 0) centerIdx += total;

    int slotSpacing = miniMode ? 13 : (isItemRow ? 18 : 24);
    int maxVisibleHalf = (screenW / slotSpacing) + 2;
    int halfSpan = min(maxVisibleHalf, total / 2);

    uint64_t drawnMask = 0; // Supports up to 64 items per group without duplicate draws
    char token[8];

    for (int offset = -halfSpan; offset <= halfSpan; offset++) {
      int idx = (centerIdx + offset) % total;
      if (idx < 0) idx += total;

      // Skip if this logical slot was already drawn (prevents even-total wrap overlap)
      if (idx < 64) {
        uint64_t bit = (1ULL << idx);
        if (drawnMask & bit) continue;
        drawnMask |= bit;
      }

      float slotPos = idx * 256.0f;
      float diff = slotPos - animPos;
      float period = total * 256.0f;
      if (diff >  period * 0.5f) diff -= period;
      if (diff < -period * 0.5f) diff += period;

      float pxCenter = (screenW * 0.5f) + (diff / 256.0f) * slotSpacing;
      bool isCenter = (offset == 0 && fabsf(diff) < 32.0f);

      char actionCode = resolveActionCode(isItemRow, idx);
      if (actionCode != 0) {
        int cx = isCenter ? (screenW / 2) : (int)roundf(pxCenter);
        if (cx + 2 < 0 || cx - 2 >= screenW) continue;
        int baseColor = (actionCode == 'S' && !upperCase) ? s_colorSelectd2 : s_colorDeselect;
        ed_drawActionIcon(actionCode, cx, yPos, baseColor, 255);
      } else {
        font_load(&font_kouzu4x5);
        if (isItemRow) {
          char c = getGroupChar(groupIdx, idx - 2, upperCase);
          token[0] = c;
          token[1] = '\0';
        } else {
          getGroupLabel(idx, miniMode, upperCase, token, sizeof(token));
        }

        int w = font_width(token);
        int drawX = isCenter
          ? (int)roundf((screenW - w) * 0.5f)
          : (int)roundf(pxCenter - w * 0.5f);
        if (drawX + w <= 0 || drawX >= screenW) continue;
        font_text(token, drawX, yPos, s_colorDeselect);
      }
    }
  }
};