// -[DLWPointerHashTable init] @ 0x1001514e4
DLWPointerHashTable *__cdecl -[DLWPointerHashTable init](DLWPointerHashTable *self, SEL a2)
{
  DLWPointerHashTable *v2; // x19
  _OWORD *v3; // x0
  objc_super v5; // [xsp+0h] [xbp-20h] BYREF

  v5.receiver = self;
  v5.super_class = (Class)&OBJC_CLASS___DLWPointerHashTable;
  v2 = -[DLWPointerHashTable init](&v5, "init");
  if ( v2 )
  {
    v3 = operator new(0x28u);
    *v3 = 0u;
    v3[1] = 0u;
    *((_DWORD *)v3 + 8) = 1065353216;
    sub_100151820(&v2->_set);
  }
  return v2;
}
