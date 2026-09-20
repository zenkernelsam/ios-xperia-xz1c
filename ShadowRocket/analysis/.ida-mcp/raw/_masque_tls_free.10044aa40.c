// _masque_tls_free @ 0x10044aa40
__int64 __fastcall masque_tls_free(__int64 result, __int64 a2)
{
  _QWORD *v2; // x19
  __int64 v3; // x0
  __int64 v4; // x0
  __int64 v5; // x0

  if ( result )
  {
    v2 = (_QWORD *)result;
    v3 = *(_QWORD *)(result + 496);
    if ( v3 )
    {
      sub_10035F014(v3, 0, 0);
      sub_10035B800(v2[62]);
      v2[62] = 0;
    }
    v4 = v2[61];
    if ( v4 )
    {
      sub_10035A4A0(v4, a2);
      v2[61] = 0;
    }
    v5 = v2[63];
    if ( v5 )
    {
      sub_1002CA1D0(v5);
      v2[63] = 0;
    }
    result = v2[64];
    if ( result )
    {
      result = sub_1002CA1D0(result);
      v2[64] = 0;
    }
  }
  return result;
}
