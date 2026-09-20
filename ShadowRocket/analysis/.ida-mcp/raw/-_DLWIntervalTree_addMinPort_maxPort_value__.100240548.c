// -[DLWIntervalTree addMinPort:maxPort:value:] @ 0x100240548
void __cdecl -[DLWIntervalTree addMinPort:maxPort:value:](
        DLWIntervalTree *self,
        SEL a2,
        unsigned __int16 a3,
        unsigned __int16 a4,
        unsigned __int64 a5)
{
  unsigned __int16 v5; // w8
  unsigned __int16 v6; // w8
  _WORD v7[4]; // [xsp+0h] [xbp-10h] BYREF
  unsigned __int64 v8; // [xsp+8h] [xbp-8h]

  if ( a4 >= a3 )
    v5 = a3;
  else
    v5 = a4;
  v7[0] = v5;
  if ( a3 <= a4 )
    v6 = a4;
  else
    v6 = a3;
  v7[1] = v6;
  v8 = a5;
  sub_100240588(&self->sanityIntervals, v7);
}
