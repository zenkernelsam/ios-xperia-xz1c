// -[NSUserDefaults setTlsLibrary:] @ 0x10003bc50
void __cdecl -[NSUserDefaults setTlsLibrary:](NSUserDefaults *self, SEL a2, id a3)
{
  objc_setAssociatedObject(self, "tlsLibrary", a3, (void *)3);
}
