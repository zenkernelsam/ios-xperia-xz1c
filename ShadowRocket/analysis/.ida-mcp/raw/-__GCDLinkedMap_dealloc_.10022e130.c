// -[_GCDLinkedMap dealloc] @ 0x10022e130
void __cdecl -[_GCDLinkedMap dealloc](_GCDLinkedMap *self, SEL a2)
{
  objc_super v3; // [xsp+0h] [xbp-20h] BYREF

  CFRelease(self->_dic);
  v3.receiver = self;
  v3.super_class = (Class)&OBJC_CLASS____GCDLinkedMap;
  -[_GCDLinkedMap dealloc](&v3, "dealloc");
}
