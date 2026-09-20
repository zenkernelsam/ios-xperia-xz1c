// _VLESS_ENC_set_bio @ 0x1004c96dc
__int64 __fastcall VLESS_ENC_set_bio(__int64 a1, __int64 a2, __int64 a3)
{
  VLESS_ENC_set0_rbio(a1, a2);
  return VLESS_ENC_set0_wbio(a1, a3);
}
