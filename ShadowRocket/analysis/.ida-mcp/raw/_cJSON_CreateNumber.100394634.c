// _cJSON_CreateNumber @ 0x100394634
_OWORD *__fastcall cJSON_CreateNumber(double a1)
{
  _OWORD *result; // x0
  int v3; // w9
  int v4; // w8

  result = off_1007E9E20(0x40u);
  if ( result )
  {
    result[2] = 0u;
    result[3] = 0u;
    *result = 0u;
    result[1] = 0u;
    *((_DWORD *)result + 6) = 8;
    *((double *)result + 6) = a1;
    if ( a1 > -2147483650.0 )
      v3 = (int)a1;
    else
      v3 = 0x80000000;
    if ( a1 < 2147483650.0 )
      v4 = v3;
    else
      v4 = 0x7FFFFFFF;
    *((_DWORD *)result + 10) = v4;
  }
  return result;
}
