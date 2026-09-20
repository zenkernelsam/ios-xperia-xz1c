// _ssh_session_new @ 0x100401cf8 size=0x64
double __fastcall ssh_session_new(__int64 a1)
{
  _QWORD *v2; // x0
  double result; // d0

  v2 = calloc(1u, 0x30910u);
  if ( v2 )
  {
    *v2 = a1;
    v2[24854] = 16;
    v2[24855] = 0x800000200000LL;
    *((_OWORD *)v2 + 53) = *(_OWORD *)&qword_10065ADF8[15];
    *((_OWORD *)v2 + 12431) = *(_OWORD *)&qword_10065ADF8[17];
    *(_QWORD *)&result = 0x80000000LL;
  }
  return result;
}