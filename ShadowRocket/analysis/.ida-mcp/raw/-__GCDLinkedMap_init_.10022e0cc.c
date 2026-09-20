// -[_GCDLinkedMap init] @ 0x10022e0cc
_GCDLinkedMap *__cdecl -[_GCDLinkedMap init](_GCDLinkedMap *self, SEL a2)
{
  _GCDLinkedMap *v2; // x19
  const __CFAllocator *Default; // x0
  objc_super v5; // [xsp+0h] [xbp-20h] BYREF

  v5.receiver = self;
  v5.super_class = (Class)&OBJC_CLASS____GCDLinkedMap;
  v2 = -[_GCDLinkedMap init](&v5, "init");
  Default = CFAllocatorGetDefault();
  v2->_dic = CFDictionaryCreateMutable(Default, 0, &kCFTypeDictionaryKeyCallBacks, &kCFTypeDictionaryValueCallBacks);
  return v2;
}
