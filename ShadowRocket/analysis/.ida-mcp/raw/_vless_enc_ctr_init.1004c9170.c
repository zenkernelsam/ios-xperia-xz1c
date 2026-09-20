// _vless_enc_ctr_init @ 0x1004c9170
__n128 __fastcall vless_enc_ctr_init(__int64 a1, __int64 a2, __int64 a3, __n128 *a4, int a5)
{
  __n128 result; // q0
  __int64 v9; // x8
  __int64 v10; // x9
  __int64 v11; // x10
  _QWORD *v12; // x9
  _BYTE v13[32]; // [xsp+8h] [xbp-48h] BYREF

  if ( a1 && a2 && a3 && a4 )
  {
    vless_enc_derive_key(v13, 32, "VLESS", a2, a3);
    if ( a5 )
    {
      if ( !(unsigned int)sub_100294EE8(v13, 256, a1 + 280) )
      {
        v9 = 556;
        v10 = 524;
        v11 = 540;
LABEL_11:
        result = *a4;
        *(__n128 *)(a1 + v11) = *a4;
        v12 = (_QWORD *)(a1 + v10);
        *v12 = 0;
        v12[1] = 0;
        *(_DWORD *)(a1 + v9) = 0;
      }
    }
    else if ( !(unsigned int)sub_100294EE8(v13, 256, a1) )
    {
      v9 = 276;
      v10 = 244;
      v11 = 260;
      goto LABEL_11;
    }
  }
  return result;
}
