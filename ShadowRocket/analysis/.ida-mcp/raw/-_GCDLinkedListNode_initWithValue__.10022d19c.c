// -[GCDLinkedListNode initWithValue:] @ 0x10022d19c
GCDLinkedListNode *__cdecl -[GCDLinkedListNode initWithValue:](GCDLinkedListNode *self, SEL a2, id a3)
{
  id v5; // x20
  GCDLinkedListNode *v6; // x0
  GCDLinkedListNode *v7; // x21
  objc_super v9; // [xsp+0h] [xbp-30h] BYREF

  v5 = objc_retain(a3);
  v9.receiver = self;
  v9.super_class = (Class)&OBJC_CLASS___GCDLinkedListNode;
  v6 = -[GCDLinkedListNode init](&v9, "init");
  v7 = v6;
  if ( v6 )
    objc_storeStrong(&v6->_value, a3);
  objc_release(v5);
  return v7;
}
