// _auth_server_param_parse @ 0x10049cef4
__int64 __fastcall auth_server_param_parse(unsigned __int8 *a1, _QWORD *a2)
{
  unsigned __int8 *v2; // x8
  unsigned int v3; // w9
  __int64 result; // x0
  unsigned int v5; // t1

  v2 = a1;
  *a2 = 0;
  v3 = *a1;
  if ( v3 - 48 > 9 )
  {
    result = 0;
  }
  else
  {
    result = 0;
    do
    {
      result = 10 * result + v3 - 48;
      v5 = *++v2;
      v3 = v5;
    }
    while ( v5 - 48 < 0xA );
  }
  if ( v3 != 58 )
    return 0;
  *a2 = v2 + 1;
  return result;
}
