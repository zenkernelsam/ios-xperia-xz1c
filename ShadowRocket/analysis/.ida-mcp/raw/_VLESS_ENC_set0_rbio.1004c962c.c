// _VLESS_ENC_set0_rbio @ 0x1004c962c
__int64 __fastcall VLESS_ENC_set0_rbio(__int64 result, __int64 a2)
{
  __int64 v3; // x20

  if ( result )
  {
    v3 = result;
    result = *(_QWORD *)(result + 16);
    if ( result != a2 )
    {
      if ( a2 && *(_QWORD *)(v3 + 24) == a2 )
      {
        sub_1002A2FA4(a2);
        result = *(_QWORD *)(v3 + 16);
      }
      if ( result )
        result = sub_1002A2E90(result);
      *(_QWORD *)(v3 + 16) = a2;
    }
  }
  return result;
}
