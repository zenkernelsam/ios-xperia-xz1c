// -[DLWIntervalTree .cxx_construct] @ 0x1002408e0
id __cdecl -[DLWIntervalTree .cxx_construct](DLWIntervalTree *self, SEL a2)
{
  self->sanityTree.center = 0;
  *(_OWORD *)&self->sanityTree.left.var0.__ptr_ = 0u;
  *(_OWORD *)&self->sanityTree.intervals.__end_ = 0u;
  *(_OWORD *)&self->sanityIntervals.var0.__cap_ = 0u;
  *(_OWORD *)&self->sanityIntervals.__begin_ = 0u;
  return self;
}
