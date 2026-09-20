// _get_home @ 0x1003f16d4
__int64 get_home()
{
  char *v0; // x0
  __int64 v2; // x0
  __int64 v3; // x1

  v0 = getenv("HOME");
  if ( v0 )
    return jv_string(v0);
  v2 = jv_string("Could not find home directory.");
  return jv_invalid_with_msg(v2, v3);
}
