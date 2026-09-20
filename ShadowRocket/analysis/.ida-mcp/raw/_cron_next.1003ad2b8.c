// _cron_next @ 0x1003ad2b8
time_t __fastcall cron_next(__int64 a1, time_t a2)
{
  tm *v3; // x0
  tm *v4; // x20
  time_t result; // x0
  time_t v6; // x21
  tm v7; // [xsp+0h] [xbp-60h] BYREF
  time_t v8; // [xsp+38h] [xbp-28h] BYREF

  v8 = a2;
  if ( !a1 )
    return -1;
  memset(&v7, 0, sizeof(v7));
  v3 = localtime_r(&v8, &v7);
  if ( !v3 )
    return -1;
  v4 = v3;
  v3->tm_isdst = -1;
  result = mktime(v3);
  if ( result == -1 )
    return result;
  v6 = result;
  if ( (unsigned int)sub_1003AD3AC(a1, v4, (unsigned int)v4->tm_year) )
    return -1;
  v4->tm_isdst = -1;
  result = mktime(v4);
  if ( result != -1 )
  {
    if ( result != v6 )
      goto LABEL_11;
    ++v4->tm_sec;
    v4->tm_isdst = -1;
    result = mktime(v4);
    if ( result != -1 )
    {
      if ( (unsigned int)sub_1003AD3AC(a1, v4, (unsigned int)v4->tm_year) )
        return -1;
LABEL_11:
      v4->tm_isdst = -1;
      return mktime(v4);
    }
  }
  return result;
}
