// -[DLWIntervalTree .cxx_destruct] @ 0x1002408a4
void __cdecl -[DLWIntervalTree .cxx_destruct](DLWIntervalTree *self, SEL a2)
{
  void *begin; // x0

  sub_100240734(&self->sanityTree);
  begin = self->sanityIntervals.__begin_;
  if ( begin )
  {
    self->sanityIntervals.__end_ = begin;
    operator delete(begin);
  }
}
