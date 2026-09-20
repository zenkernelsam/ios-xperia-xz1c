// _ssh_ec_curve_to_name @ 0x100401024
const char *__fastcall ssh_ec_curve_to_name(int a1)
{
  const char *v1; // x9
  const char *v2; // x10

  v1 = "ecdsa-sha2-nistp521";
  v2 = "ecdsa-sha2-nistp384";
  if ( a1 != 715 )
    v2 = 0;
  if ( a1 != 716 )
    v1 = v2;
  if ( a1 == 415 )
    return "ecdsa-sha2-nistp256";
  else
    return v1;
}
