// _wireguard_nacl_box_precompute @ 0x1003a2a34
double __fastcall wireguard_nacl_box_precompute(_OWORD *a1, __int64 a2, __int64 a3)
{
  double result; // d0
  _QWORD v5[2]; // [xsp+8h] [xbp-48h] BYREF
  _BYTE v6[32]; // [xsp+18h] [xbp-38h] BYREF

  v5[0] = 0;
  v5[1] = 0;
  if ( a1 && a2 && a3 )
  {
    if ( (unsigned int)sub_1002B8824(v6, a2, a3) == 1 )
    {
      sub_1003A2ACC(a1, v5, v6);
      sub_1002DC078(v6, 32);
    }
    else
    {
      *a1 = 0u;
      a1[1] = 0u;
      return 0.0;
    }
  }
  return result;
}
