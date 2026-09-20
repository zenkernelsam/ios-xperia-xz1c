// -[DLWIntervalTree valueOfPort:] @ 0x10024077c
unsigned __int64 __cdecl -[DLWIntervalTree valueOfPort:](DLWIntervalTree *self, SEL a2, unsigned __int16 a3)
{
  unsigned __int64 v3; // x19
  unsigned __int64 v4; // x1
  _QWORD *v6; // [xsp+0h] [xbp-30h] BYREF
  _QWORD *v7; // [xsp+8h] [xbp-28h]
  unsigned __int16 v8; // [xsp+1Eh] [xbp-12h] BYREF

  v8 = a3;
  sub_1002407E4(&v6, &self->sanityTree, &v8, &v8);
  if ( v7 != v6 )
  {
    v3 = v6[1];
LABEL_4:
    v7 = v6;
    operator delete(v6);
    return v3;
  }
  v3 = 0;
  v4 = 0;
  if ( v7 )
    goto LABEL_4;
  return v4;
}
