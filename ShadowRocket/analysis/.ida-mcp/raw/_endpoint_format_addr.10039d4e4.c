// _endpoint_format_addr @ 0x10039d4e4
__int64 __fastcall endpoint_format_addr(char *a1, size_t a2, __int64 a3)
{
  __int64 v3; // x8
  int v4; // w8
  int v5; // w0

  v3 = 0;
  if ( a1 && a2 && a3 )
  {
    v4 = *(_DWORD *)a3;
    if ( *(int *)a3 > 2 )
    {
      if ( v4 == 3 )
      {
        v5 = snprintf(a1, a2, "derp://%d");
        return v5 & (unsigned int)~(v5 >> 31);
      }
      if ( v4 == 4 )
      {
        v5 = snprintf(a1, a2, "peer-relay://%s:%u/vni/%u");
        return v5 & (unsigned int)~(v5 >> 31);
      }
    }
    else
    {
      if ( v4 == 1 )
      {
        v5 = snprintf(a1, a2, "%d.%d.%d.%d:%d");
        return v5 & (unsigned int)~(v5 >> 31);
      }
      if ( v4 == 2 )
      {
        v5 = snprintf(
               a1,
               a2,
               "[%02x%02x:%02x%02x:%02x%02x:%02x%02x:%02x%02x:%02x%02x:%02x%02x:%02x%02x]:%d",
               *(unsigned __int8 *)(a3 + 8),
               *(unsigned __int8 *)(a3 + 9),
               *(unsigned __int8 *)(a3 + 10),
               *(unsigned __int8 *)(a3 + 11),
               *(unsigned __int8 *)(a3 + 12),
               *(unsigned __int8 *)(a3 + 13));
        return v5 & (unsigned int)~(v5 >> 31);
      }
    }
    v5 = snprintf(a1, a2, "unknown");
    return v5 & (unsigned int)~(v5 >> 31);
  }
  return v3;
}
