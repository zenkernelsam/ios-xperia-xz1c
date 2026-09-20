// _block_has_main @ 0x1003ba434
__int64 *__fastcall block_has_main(__int64 *result)
{
  int v1; // w8

  if ( result )
  {
    do
    {
      v1 = *((_DWORD *)result + 4);
      if ( v1 == 35 )
        break;
      result = (__int64 *)*result;
    }
    while ( result );
    return (__int64 *)(v1 == 35);
  }
  return result;
}
