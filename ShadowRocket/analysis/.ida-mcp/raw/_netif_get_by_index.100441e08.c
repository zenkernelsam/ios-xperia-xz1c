// _netif_get_by_index @ 0x100441e08
__int64 *__fastcall netif_get_by_index(int a1)
{
  __int64 *result; // x0

  if ( !a1 )
    return 0;
  result = &netif_list;
  do
    result = (__int64 *)*result;
  while ( result && a1 != (unsigned __int8)(*((_BYTE *)result + 214) + 1) );
  return result;
}
