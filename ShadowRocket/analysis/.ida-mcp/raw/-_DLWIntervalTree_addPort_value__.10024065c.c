// -[DLWIntervalTree addPort:value:] @ 0x10024065c
void __cdecl -[DLWIntervalTree addPort:value:](DLWIntervalTree *self, SEL a2, unsigned __int16 a3, unsigned __int64 a4)
{
  _WORD v4[4]; // [xsp+0h] [xbp-10h] BYREF
  unsigned __int64 v5; // [xsp+8h] [xbp-8h]

  v4[0] = a3;
  v4[1] = a3;
  v5 = a4;
  sub_100240588(&self->sanityIntervals, v4);
}
