// -[DLWTrieRule dealloc] @ 0x1001a5424
void __cdecl -[DLWTrieRule dealloc](DLWTrieRule *self, SEL a2)
{
  objc_super v3; // [xsp+10h] [xbp-20h] BYREF

  -[DLWTrieRule close](self, "close");
  v3.receiver = self;
  v3.super_class = (Class)&OBJC_CLASS___DLWTrieRule;
  -[DLWTrieRule dealloc](&v3, "dealloc");
}
