// _HUF_selectDecoder @ 0x1004d4f74
bool __fastcall HUF_selectDecoder(unsigned __int64 a1, unsigned __int64 a2)
{
  __int64 v2; // x8
  _DWORD *v3; // x8
  unsigned int v4; // w9

  if ( a2 >= a1 )
    v2 = 15;
  else
    v2 = (unsigned int)(16 * a2 / a1);
  v3 = (_DWORD *)((char *)&unk_100673DB0 + 16 * v2);
  v4 = *v3 + v3[1] * (a1 >> 8);
  LODWORD(v3) = v3[2] + v3[3] * (a1 >> 8);
  return (unsigned int)v3 + ((unsigned int)v3 >> 5) < v4;
}
