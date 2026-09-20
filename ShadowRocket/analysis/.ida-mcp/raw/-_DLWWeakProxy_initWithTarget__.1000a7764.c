// -[DLWWeakProxy initWithTarget:] @ 0x1000a7764
DLWWeakProxy *__cdecl -[DLWWeakProxy initWithTarget:](DLWWeakProxy *self, SEL a2, id a3)
{
  objc_storeWeak(&self->_target, a3);
  return self;
}
