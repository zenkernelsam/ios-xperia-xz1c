// _onig_reg_init @ 0x1003d6cc4
__int64 __fastcall onig_reg_init(__int64 a1, int a2, unsigned int a3, __int64 a4, __int64 a5)
{
  __int64 result; // x0
  int v11; // w8
  unsigned int v12; // w8
  __int64 v13; // [xsp+8h] [xbp-38h] BYREF

  v13 = a4;
  *(_OWORD *)a1 = 0u;
  *(_OWORD *)(a1 + 16) = 0u;
  *(_OWORD *)(a1 + 32) = 0u;
  *(_OWORD *)(a1 + 48) = 0u;
  *(_OWORD *)(a1 + 64) = 0u;
  *(_OWORD *)(a1 + 80) = 0u;
  *(_OWORD *)(a1 + 96) = 0u;
  *(_OWORD *)(a1 + 112) = 0u;
  *(_OWORD *)(a1 + 128) = 0u;
  *(_OWORD *)(a1 + 144) = 0u;
  *(_OWORD *)(a1 + 160) = 0u;
  *(_OWORD *)(a1 + 176) = 0u;
  *(_OWORD *)(a1 + 192) = 0u;
  *(_OWORD *)(a1 + 208) = 0u;
  *(_OWORD *)(a1 + 224) = 0u;
  *(_OWORD *)(a1 + 240) = 0u;
  *(_OWORD *)(a1 + 256) = 0u;
  *(_OWORD *)(a1 + 272) = 0u;
  *(_OWORD *)(a1 + 288) = 0u;
  *(_OWORD *)(a1 + 304) = 0u;
  *(_OWORD *)(a1 + 320) = 0u;
  *(_OWORD *)(a1 + 336) = 0u;
  *(_OWORD *)(a1 + 352) = 0u;
  *(_OWORD *)(a1 + 368) = 0u;
  *(_OWORD *)(a1 + 384) = 0u;
  *(_OWORD *)(a1 + 400) = 0u;
  *(_OWORD *)(a1 + 416) = 0u;
  *(_OWORD *)(a1 + 432) = 0u;
  *(_QWORD *)(a1 + 448) = 0;
  if ( (byte_100802FC0 & 1) == 0 )
  {
    if ( (unsigned int)onig_initialize(&v13, 1) )
      return 4294967273LL;
    onig_warning("You didn't call onig_initialize() explicitly");
  }
  if ( !a1 )
    return 4294967266LL;
  if ( !a4 )
    return 4294967275LL;
  if ( (~a2 & 0x180) == 0 )
    return 4294966893LL;
  result = 0;
  v11 = *(_DWORD *)(a5 + 12) | a2;
  *(_QWORD *)(a1 + 96) = a4;
  if ( (a2 & 0x40) != 0 )
    v11 &= ~8u;
  *(_DWORD *)(a1 + 104) = v11;
  *(_QWORD *)(a1 + 112) = a5;
  if ( (v11 & 0x8000) != 0 )
    v12 = (a3 & 0xBFEFFFFE) + 1;
  else
    v12 = a3;
  *(_DWORD *)(a1 + 136) = 0;
  *(_QWORD *)(a1 + 160) = 0;
  *(_QWORD *)(a1 + 448) = 0;
  *(_QWORD *)a1 = 0;
  *(_QWORD *)(a1 + 128) = 0;
  *(_QWORD *)(a1 + 16) = 0;
  *(_QWORD *)(a1 + 24) = 0;
  *(_DWORD *)(a1 + 120) = v12;
  return result;
}
