#pragma once
namespace oni_profile {
// Neutral silhouette generated at build time. No account data or profile asset.
constexpr unsigned guest_pixel(int x,int y,int frame) {
   int dx=x-19, dy=y-13, body=y-35;
   if(dx*dx+dy*dy<=36 || dx*dx+body*body<=148)return 0xfff9f6f2u;
   unsigned glow=frame<29?frame:58-frame;
   return 0xff000000u|((150+glow+y)<<16)|((84+glow+x)<<8)|(47+glow);
}
}
