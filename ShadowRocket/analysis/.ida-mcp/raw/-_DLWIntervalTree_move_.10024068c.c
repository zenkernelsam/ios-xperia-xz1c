// -[DLWIntervalTree move] @ 0x10024068c
void __cdecl -[DLWIntervalTree move](DLWIntervalTree *self, SEL a2)
{
  _BYTE v3[48]; // [xsp+0h] [xbp-40h] BYREF

  sub_1002409A8(v3, &self->sanityIntervals, 16, 1, 512, 0, 0);
  sub_1002406E4(&self->sanityTree, v3);
  sub_100240734(v3);
}
