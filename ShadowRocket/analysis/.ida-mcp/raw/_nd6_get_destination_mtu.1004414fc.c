// _nd6_get_destination_mtu @ 0x1004414fc
__int64 __fastcall nd6_get_destination_mtu(__int64 a1, __int64 a2)
{
  int v3; // w0
  char *v4; // x8
  __int64 result; // x0

  v3 = sub_100440D5C(a1);
  if ( v3 < 0
    || (v4 = (char *)&destination_cache + 48 * v3, result = *((unsigned __int16 *)v4 + 20), !*((_WORD *)v4 + 20)) )
  {
    if ( a2 )
      return *(unsigned __int16 *)(a2 + 202);
    else
      return 1280;
  }
  return result;
}
