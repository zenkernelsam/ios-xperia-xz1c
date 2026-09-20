// _ssh_chacha_ivsetup @ 0x1003fd7ec
_DWORD *__fastcall ssh_chacha_ivsetup(_DWORD *result, _DWORD *a2, _DWORD *a3)
{
  int v3; // w8

  if ( a3 )
  {
    result[12] = *a3;
    v3 = a3[1];
  }
  else
  {
    v3 = 0;
    result[12] = 0;
  }
  result[13] = v3;
  result[14] = *a2;
  result[15] = a2[1];
  return result;
}
