// -[GCDLinkedMapEnumerator initWithLinkedMap:isKey:] @ 0x10022e814
GCDLinkedMapEnumerator *__cdecl -[GCDLinkedMapEnumerator initWithLinkedMap:isKey:](
        GCDLinkedMapEnumerator *self,
        SEL a2,
        id a3,
        bool a4)
{
  id *v6; // x19
  GCDLinkedMapEnumerator *v7; // x0
  GCDLinkedMapEnumerator *v8; // x21
  objc_super v10; // [xsp+0h] [xbp-30h] BYREF

  v6 = (id *)objc_retain(a3);
  v10.receiver = self;
  v10.super_class = (Class)&OBJC_CLASS___GCDLinkedMapEnumerator;
  v7 = -[GCDLinkedMapEnumerator init](&v10, "init");
  v8 = v7;
  if ( v7 )
  {
    v7->_isKey = a4;
    objc_storeWeak((id *)&v7->_linkedMap, v6);
    objc_storeStrong((id *)&v8->_currentNode, v6[3]);
  }
  objc_release(v6);
  return v8;
}
