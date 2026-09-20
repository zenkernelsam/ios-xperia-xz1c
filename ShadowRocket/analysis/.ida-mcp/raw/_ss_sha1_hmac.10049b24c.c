// _ss_sha1_hmac @ 0x10049b24c
__int64 __fastcall ss_sha1_hmac(__int64 a1, __int64 a2, int a3, __int64 a4, __int64 a5, const void *a6, size_t a7)
{
  void *v13; // x0
  __int64 v14; // x0
  __int64 result; // x0
  _BYTE v16[80]; // [xsp+4h] [xbp-ACh] BYREF
  __int64 v17; // [xsp+54h] [xbp-5Ch] BYREF
  __int16 v18; // [xsp+5Ch] [xbp-54h]

  __memcpy_chk(v16, a4, a5, 80);
  v13 = memcpy(&v16[a5], a6, a7);
  v14 = sub_1002686EC(v13);
  result = sub_100271474(v14, v16, (int)a7 + (int)a5, a2, a3, &v17, 0);
  *(_QWORD *)a1 = v17;
  *(_WORD *)(a1 + 8) = v18;
  return result;
}
