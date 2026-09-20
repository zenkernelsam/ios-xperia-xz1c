// -[DLWPointerHashTable initWithCapacity:] @ 0x100151564
DLWPointerHashTable *__cdecl -[DLWPointerHashTable initWithCapacity:](
        DLWPointerHashTable *self,
        SEL a2,
        unsigned __int64 a3)
{
  DLWPointerHashTable *v4; // x19
  _OWORD *v5; // x0
  objc_super v7; // [xsp+0h] [xbp-30h] BYREF

  v7.receiver = self;
  v7.super_class = (Class)&OBJC_CLASS___DLWPointerHashTable;
  v4 = -[DLWPointerHashTable init](&v7, "init");
  if ( v4 )
  {
    v5 = operator new(0x28u);
    *v5 = 0u;
    v5[1] = 0u;
    *((_DWORD *)v5 + 8) = 1065353216;
    sub_100151820(&v4->_set);
    sub_100151890((int)v4->_set.var0.__ptr_, vcvtps_u32_f32((float)a3 / *((float *)v4->_set.var0.__ptr_ + 8)));
  }
  return v4;
}
