// _ssh_ec_curve_identifier @ 0x100401058
const char *__fastcall ssh_ec_curve_identifier(int a1)
{
  const char *v1; // x9
  const char *v2; // x10

  v1 = "nistp521";
  v2 = "nistp384";
  if ( a1 != 715 )
    v2 = 0;
  if ( a1 != 716 )
    v1 = v2;
  if ( a1 == 415 )
    return "nistp256";
  else
    return v1;
}
