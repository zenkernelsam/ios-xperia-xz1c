// _cJSON_CreateObject @ 0x1003947ec
double cJSON_CreateObject()
{
  _OWORD *v0; // x0
  double result; // d0

  v0 = off_1007E9E20(0x40u);
  if ( v0 )
  {
    v0[2] = 0u;
    v0[3] = 0u;
    *v0 = 0u;
    v0[1] = 0u;
    *((_DWORD *)v0 + 6) = 64;
    return 0.0;
  }
  return result;
}
