#include "ToolIcons.h"
#include <View.h>
#include <GradientLinear.h>
#include <string.h>

// Rysuje na białym i czarnym tle, aby obliczyć idealny kanał alfa + supersampling 4x (128x128 -> 32x32)
static BBitmap* RenderSuperSampled(ToolIconType type) {
    const int S = 4;
    const int W = 32, H = 32;
    const int HW = W * S, HH = H * S;
    BRect hiRect(0, 0, HW - 1, HH - 1);

    auto renderOnBg = [&](rgb_color bg) -> BBitmap* {
        BBitmap* bmp = new BBitmap(hiRect, B_RGB32, true);
        BView* v = new BView(hiRect, "d", B_FOLLOW_NONE, B_WILL_DRAW);
        bmp->Lock();
        bmp->AddChild(v);
        v->SetHighColor(bg);
        v->FillRect(hiRect);
        v->SetLineMode(B_ROUND_CAP, B_ROUND_JOIN);

        switch (type) {
            case ICON_SELECT_SAFE: {
                BPoint sh[] = {BPoint(64, 10), BPoint(112, 26), BPoint(106, 76), BPoint(64, 118), BPoint(22, 76), BPoint(16, 26)};
                BGradientLinear g(BPoint(0, 10), BPoint(0, 118));
                g.AddColor(make_color(90, 215, 100), 0);
                g.AddColor(make_color(30, 135, 45), 255);
                v->FillPolygon(sh, 6, g);
                v->SetHighColor(20, 95, 30); v->SetPenSize(5.0f); v->StrokePolygon(sh, 6);
                v->SetHighColor(255, 255, 255); v->SetPenSize(12.0f);
                v->StrokeLine(BPoint(40, 66), BPoint(58, 84));
                v->StrokeLine(BPoint(58, 84), BPoint(90, 44));
                break;
            }
            case ICON_SELECT_ALL: {
                v->SetHighColor(170, 200, 240); v->FillRoundRect(BRect(32, 10, 112, 90), 14, 14);
                v->SetHighColor(60, 105, 165); v->SetPenSize(5.0f); v->StrokeRoundRect(BRect(32, 10, 112, 90), 14, 14);
                BGradientLinear g(BPoint(0, 32), BPoint(0, 112));
                g.AddColor(make_color(70, 155, 245), 0); g.AddColor(make_color(30, 90, 185), 255);
                v->FillRoundRect(BRect(16, 32, 96, 112), 14, 14, g);
                v->SetHighColor(20, 60, 135); v->StrokeRoundRect(BRect(16, 32, 96, 112), 14, 14);
                v->SetHighColor(255, 255, 255); v->SetPenSize(11.0f);
                v->StrokeLine(BPoint(34, 72), BPoint(52, 90));
                v->StrokeLine(BPoint(52, 90), BPoint(80, 52));
                break;
            }
            case ICON_SELECT_NONE: {
                BGradientLinear g(BPoint(0, 20), BPoint(0, 108));
                g.AddColor(make_color(250, 250, 252), 0); g.AddColor(make_color(200, 205, 215), 255);
                v->FillRoundRect(BRect(20, 20, 108, 108), 16, 16, g);
                v->SetHighColor(85, 90, 100); v->SetPenSize(6.0f); v->StrokeRoundRect(BRect(20, 20, 108, 108), 16, 16);
                break;
            }
            case ICON_SAVE_PRESET: {
                BGradientLinear g(BPoint(0, 14), BPoint(0, 114));
                g.AddColor(make_color(75, 140, 230), 0); g.AddColor(make_color(35, 80, 165), 255);
                v->FillRoundRect(BRect(16, 14, 112, 114), 10, 10, g);
                v->SetHighColor(20, 50, 115); v->SetPenSize(5.0f); v->StrokeRoundRect(BRect(16, 14, 112, 114), 10, 10);
                v->SetHighColor(235, 240, 245); v->FillRect(BRect(32, 16, 86, 50));
                v->SetHighColor(252, 252, 252); v->FillRect(BRect(32, 68, 96, 112));
                v->SetHighColor(215, 60, 50); v->FillRect(BRect(32, 68, 96, 82));
                break;
            }
            case ICON_DRY_RUN: {
                v->SetHighColor(252, 250, 238); v->FillRoundRect(BRect(18, 12, 90, 110), 6, 6);
                v->SetHighColor(80, 80, 90); v->SetPenSize(5.0f); v->StrokeRoundRect(BRect(18, 12, 90, 110), 6, 6);
                v->StrokeLine(BPoint(32, 34), BPoint(74, 34));
                v->StrokeLine(BPoint(32, 54), BPoint(68, 54));
                v->StrokeLine(BPoint(32, 74), BPoint(58, 74));
                v->SetHighColor(190, 230, 255); v->FillEllipse(BPoint(84, 84), 24, 24);
                v->SetHighColor(30, 85, 150); v->SetPenSize(7.0f); v->StrokeEllipse(BPoint(84, 84), 24, 24);
                v->SetPenSize(11.0f); v->StrokeLine(BPoint(102, 102), BPoint(118, 118));
                break;
            }
            case ICON_RESCAN:
            default: {
                v->SetHighColor(235, 115, 30); v->SetPenSize(14.0f);
                v->StrokeArc(BRect(22, 22, 106, 106), 35, 290);
                v->FillTriangle(BPoint(116, 24), BPoint(82, 24), BPoint(116, 58));
                break;
            }
        }
        v->Sync();
        bmp->RemoveChild(v);
        delete v;
        bmp->Unlock();
        return bmp;
    };

    BBitmap* bBlack = renderOnBg(make_color(0, 0, 0));
    BBitmap* bWhite = renderOnBg(make_color(255, 255, 255));

    BBitmap* out = new BBitmap(BRect(0, 0, W - 1, H - 1), B_RGBA32);
    uint8* dst = (uint8*)out->Bits();
    int dstBPR = out->BytesPerRow();
    uint8* srcB = (uint8*)bBlack->Bits();
    uint8* srcW = (uint8*)bWhite->Bits();
    int srcBPR = bBlack->BytesPerRow();

    for (int y = 0; y < H; ++y) {
        for (int x = 0; x < W; ++x) {
            int sumR = 0, sumG = 0, sumB = 0, sumA = 0;
            for (int dy = 0; dy < S; ++dy) {
                for (int dx = 0; dx < S; ++dx) {
                    int off = (y * S + dy) * srcBPR + (x * S + dx) * 4;
                    int bB = srcB[off + 0], gB = srcB[off + 1], rB = srcB[off + 2];
                    int bW = srcW[off + 0], gW = srcW[off + 1], rW = srcW[off + 2];
                    int a = 255 - ((rW - rB + gW - gB + bW - bB) / 3);
                    if (a < 0)
                        a = 0;
                    if (a > 255)
                        a = 255;
                    sumR += rB; sumG += gB; sumB += bB; sumA += a;
                }
            }
            int dOff = y * dstBPR + x * 4;
            dst[dOff + 0] = sumB / (S * S);
            dst[dOff + 1] = sumG / (S * S);
            dst[dOff + 2] = sumR / (S * S);
            dst[dOff + 3] = sumA / (S * S);
        }
    }

    delete bBlack;
    delete bWhite;
    return out;
}

BBitmap* ToolIcons::CreateIcon(ToolIconType type) {
    return RenderSuperSampled(type);
}
