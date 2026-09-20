// -[DLWMkcpRoundTripInfo update:current:] @ 0x1004508e0
// local variable allocation has failed, the output may be wrong!
void __cdecl -[DLWMkcpRoundTripInfo update:current:](
        DLWMkcpRoundTripInfo *self,
        SEL a2,
        unsigned int a3,
        unsigned int a4)
{
  __int64 v4; // x19
  __int64 v5; // x21
  unsigned int v7; // w22
  int v8; // w22
  unsigned int v9; // w0
  unsigned int v10; // w21
  unsigned int v11; // w21
  unsigned int v12; // w22
  unsigned int v13; // w23
  unsigned int v14; // w0
  int v15; // w8
  unsigned int v16; // w8

  if ( (a3 & 0x80000000) == 0 )
  {
    v4 = *(_QWORD *)&a4;
    v5 = *(_QWORD *)&a3;
    if ( -[DLWMkcpRoundTripInfo smoothedTime](self, "smoothedTime") )
    {
      v7 = -[DLWMkcpRoundTripInfo smoothedTime](self, "smoothedTime");
      if ( -[DLWMkcpRoundTripInfo smoothedTime](self, "smoothedTime") <= (unsigned int)v5 )
        v8 = v5 - v7;
      else
        v8 = -[DLWMkcpRoundTripInfo smoothedTime](self, "smoothedTime") - v5;
      -[DLWMkcpRoundTripInfo setVariation:](
        self,
        "setVariation:",
        (3 * -[DLWMkcpRoundTripInfo variation](self, "variation") + v8) >> 2);
      v9 = -[DLWMkcpRoundTripInfo smoothedTime](self, "smoothedTime");
      -[DLWMkcpRoundTripInfo setSrtt:](self, "setSrtt:", ((_DWORD)v5 - v9 + 8 * v9) >> 3);
      v10 = -[DLWMkcpRoundTripInfo smoothedTime](self, "smoothedTime");
      if ( v10 < -[DLWMkcpRoundTripInfo minRtt](self, "minRtt") )
        -[DLWMkcpRoundTripInfo setSrtt:](self, "setSrtt:", -[DLWMkcpRoundTripInfo minRtt](self, "minRtt"));
    }
    else
    {
      -[DLWMkcpRoundTripInfo setSrtt:](self, "setSrtt:", v5);
      -[DLWMkcpRoundTripInfo setVariation:](self, "setVariation:", (unsigned int)v5 >> 1);
    }
    v11 = -[DLWMkcpRoundTripInfo minRtt](self, "minRtt");
    v12 = -[DLWMkcpRoundTripInfo variation](self, "variation");
    v13 = -[DLWMkcpRoundTripInfo smoothedTime](self, "smoothedTime");
    v14 = -[DLWMkcpRoundTripInfo variation](self, "variation");
    v15 = 4 * v14;
    if ( v11 >= 4 * v12 )
      v15 = v14;
    v16 = v15 + v13;
    if ( v16 >= 0x2710 )
      v16 = 10000;
    -[DLWMkcpRoundTripInfo setRto:](self, "setRto:", v16 + (v16 >> 2));
    -[DLWMkcpRoundTripInfo setUpdatedTimestamp:](self, "setUpdatedTimestamp:", v4);
  }
}
