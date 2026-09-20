// _shake_out @ 0x1004c039c
_QWORD *__fastcall shake_out(_QWORD *result, _BYTE *a2, __int64 a3)
{
  _QWORD *v3; // x19
  int v4; // w8
  __int64 v5; // x20
  int v7; // w9

  v3 = result;
  v4 = *((_DWORD *)result + 50);
  if ( a3 )
  {
    v5 = a3;
    do
    {
      if ( v4 >= *((_DWORD *)v3 + 51) )
      {
        result = sha3_keccakf(v3);
        v4 = 0;
      }
      v7 = v4 + 1;
      *a2++ = *((_BYTE *)v3 + v4++);
      --v5;
    }
    while ( v5 );
  }
  else
  {
    v7 = *((_DWORD *)result + 50);
  }
  *((_DWORD *)v3 + 50) = v7;
  return result;
}
