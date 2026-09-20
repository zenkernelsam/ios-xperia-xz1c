// _VLESS_VISION_new @ 0x1004cedb4
double __fastcall VLESS_VISION_new(_OWORD *a1)
{
  char *v2; // x0
  double result; // d0

  if ( a1 )
  {
    v2 = (char *)calloc(1u, 0x180u);
    if ( v2 )
    {
      *(_OWORD *)v2 = *a1;
      *(_QWORD *)(v2 + 20) = 0x100000001LL;
      *((_DWORD *)v2 + 14) = 1;
      *(_QWORD *)(v2 + 68) = 0x800000001LL;
      *(_QWORD *)&result = 0x800000001LL;
    }
  }
  return result;
}
