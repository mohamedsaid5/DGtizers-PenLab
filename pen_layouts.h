#pragma once

// Catalog IDs are stable indexes of the recovered manufacturer/model records,
// not USB IDs. A layout describes the supplied pen. A replacement pen can
// differ. Never infer the absence of a control from a missing input packet.
namespace penlayout {
constexpr int unknown=-1;
constexpr int tail=4;
constexpr int encode(int sideCount,bool eraser) {return sideCount|(eraser?tail:0);}
constexpr bool valid(int profile) {return profile>=0&&profile<=7;}
constexpr int sides(int profile) {return valid(profile)?profile&3:-1;}
constexpr bool rear(int profile) {return valid(profile)&&(profile&tail);}
constexpr int bundled(int id){
    switch(id){
    // Editable working layouts for W11 and P05 bundles. Never treat
    // the count as evidence that a physical button has passed.
    case 15:case 18:case 20:case 74:
    case 11:case 17:case 21:case 124:case 125:return encode(2,false);
    // XP-Pen Star G960S / Plus manual, Pen settings (First Button) and PH2 eraser.
    // https://download01.xp-pen.com/file/2020/04/Star%20G960S%26Star%20G960S%20Plus%20Manual%28English%29.pdf
    // https://www.xp-pen.com/product/ph2-battery-free-stylus.html
    case 0:return encode(1,true);
    case 81:return encode(1,false);
    // X3 Elite with two shortcut keys; the optional Elite Plus adds an eraser.
    // https://www.xp-pen.com/product/x3-elite-x3-elite-plus-stylus.html
    // https://www.xp-pen.com/product/deco-l-deco-lw-bluetooth.html
    // https://www.xp-pen.com/product/deco-m-deco-mw-bluetooth.html
    // https://www.xp-pen.com/product/artist-12-2nd-gen.html
    case 91:case 92:case 93:case 94:case 96:case 97:case 98:case 99:
    case 100:case 101:case 102:case 103:case 104:case 105:case 106:
    case 164:case 165:case 166:case 167:case 172:case 173:case 174:case 175:
    case 178:case 179:case 180:case 181:case 183:case 184:case 185:case 186:
        return encode(2,false);
    // X3 Pro PD21C. Exclude bundles with multiple different styluses.
    // https://www.xp-pen.com/product/x3-pro-smart-chip-stylus.html
    // https://www.xp-pen.com/store/buy/x3-pro-stylus.html
    // https://www.xp-pen.com/product/artist-pro-14-gen-2.html
    // https://www.xp-pen.com/product/artist-pro-16-gen-2.html
    case 39:case 45:case 46:case 52:case 53:case 55:case 58:case 59:
        return encode(2,true);
    // Wacom 4K LP-1100K and Wacom One Standard CP92303B2Z.
    // https://estore.wacom.com/en-us/wacom-pen-4k-lp1100k.html
    // https://estore.wacom.com/en-gb/wacom-one-standard-pen-cp92303b2z.html
    case 22:case 23:case 24:case 33:case 122:case 123:
    case 31:case 37:case 64:case 71:return encode(2,false);
    // Wacom Pro Pen 2.
    // https://estore.wacom.com/media/sebwite/productdownloads/i/n/intuos_pro_factsheet_en_weg_36.pdf
    // https://community.wacom.com/en-us/new-pro-pen-slim-joins-wacoms-professional-pen-portfolio/
    case 42:case 56:case 117:case 118:case 119:case 120:
    case 191:case 192:case 193:case 194:return encode(2,true);
    // Wacom 2025 Intuos Pro. Standard Pro Pen 3, not optional 3E.
    // https://www.wacom.com/en-us/products/pen-tablets/wacom-intuos-pro
    case 38:case 40:case 43:return encode(3,false);
    default:return unknown;
    }
}
}
