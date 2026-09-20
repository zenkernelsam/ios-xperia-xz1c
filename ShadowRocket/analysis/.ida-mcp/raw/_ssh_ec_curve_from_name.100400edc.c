// _ssh_ec_curve_from_name @ 0x100400edc
__int64 __fastcall ssh_ec_curve_from_name(const char *a1, unsigned __int64 a2, int *a3)
{
  __int64 result; // x0
  int v6; // w8

  result = 0xFFFFFFFFLL;
  if ( a1 && a3 )
  {
    if ( a2 < 0x13 )
    {
      if ( a2 != 18 )
      {
        if ( a2 < 8 )
          return result;
        goto LABEL_14;
      }
    }
    else
    {
      if ( !strncmp(a1, "ecdsa-sha2-nistp256", 0x13u) )
        goto LABEL_18;
      if ( !strncmp(a1, "ecdsa-sha2-nistp384", 0x13u) )
        goto LABEL_19;
      if ( !strncmp(a1, "ecdsa-sha2-nistp521", 0x13u) )
      {
LABEL_20:
        v6 = 716;
        goto LABEL_21;
      }
    }
    if ( !strncmp(a1, "ecdh-sha2-nistp256", 0x12u) )
      goto LABEL_18;
    if ( strncmp(a1, "ecdh-sha2-nistp384", 0x12u) )
    {
      if ( !strncmp(a1, "ecdh-sha2-nistp521", 0x12u) )
        goto LABEL_20;
LABEL_14:
      if ( strncmp(a1, "nistp256", 8u) )
      {
        if ( strncmp(a1, "nistp384", 8u) )
        {
          if ( strncmp(a1, "nistp521", 8u) )
            return 0xFFFFFFFFLL;
          goto LABEL_20;
        }
        goto LABEL_19;
      }
LABEL_18:
      v6 = 415;
LABEL_21:
      *a3 = v6;
      return 0;
    }
LABEL_19:
    v6 = 715;
    goto LABEL_21;
  }
  return result;
}
