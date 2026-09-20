// -[MMDB dealloc] @ 0x1002447e0
void __cdecl -[MMDB dealloc](MMDB *self, SEL a2)
{
  objc_super v3; // [xsp+0h] [xbp-20h] BYREF

  MMDB_close(&self->db);
  v3.receiver = self;
  v3.super_class = (Class)&OBJC_CLASS___MMDB;
  -[MMDB dealloc](&v3, "dealloc");
}
