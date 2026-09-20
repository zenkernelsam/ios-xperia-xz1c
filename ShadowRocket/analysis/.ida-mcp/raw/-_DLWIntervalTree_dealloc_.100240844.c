// -[DLWIntervalTree dealloc] @ 0x100240844
void __cdecl -[DLWIntervalTree dealloc](DLWIntervalTree *self, SEL a2)
{
  objc_super v3; // [xsp+0h] [xbp-20h] BYREF

  self->sanityTree.intervals.__end_ = self->sanityTree.intervals.__begin_;
  sub_10024094C(&self->sanityTree.left, 0);
  sub_10024094C(&self->sanityTree.right, 0);
  v3.receiver = self;
  v3.super_class = (Class)&OBJC_CLASS___DLWIntervalTree;
  -[DLWIntervalTree dealloc](&v3, "dealloc");
}
