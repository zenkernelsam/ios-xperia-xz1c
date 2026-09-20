// -[DLWLwipSocket alternateAddressDelay] @ 0x10000f4a0 size=0x90
double __cdecl -[DLWLwipSocket alternateAddressDelay](DLWLwipSocket *self, SEL a2)
{
  double v2; // d8
  _QWORD v4[6]; // [xsp+0h] [xbp-70h] BYREF
  __int64 v5; // [xsp+30h] [xbp-40h] BYREF
  double *v6; // [xsp+38h] [xbp-38h]
  __int64 v7; // [xsp+40h] [xbp-30h]
  __int64 v8; // [xsp+48h] [xbp-28h]

  v5 = 0;
  v6 = (double *)&v5;
  v7 = 0x2020000000LL;
  v8 = 0;
  v4[0] = _NSConcreteStackBlock;
  v4[1] = 3254779904LL;
  v4[2] = sub_10000F548;
  v4[3] = &unk_100718970;
  v4[4] = self;
  v4[5] = &v5;
  -[DLWLwipSocket performBlock:](self, "performBlock:", v4);
  v2 = v6[3];
  _Block_object_dispose(&v5, 8);
  return v2;
}