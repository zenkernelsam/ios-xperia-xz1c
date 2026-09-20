// _ZSTD_checkContinuity @ 0x1004e67dc
_QWORD *__fastcall ZSTD_checkContinuity(_QWORD *result, __int64 a2, __int64 a3)
{
  __int64 v3; // x8

  if ( a3 )
  {
    v3 = result[3736];
    if ( v3 != a2 )
    {
      result[3739] = v3;
      result[3738] = a2 + result[3737] - v3;
      result[3737] = a2;
      result[3736] = a2;
    }
  }
  return result;
}
