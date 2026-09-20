// -[DLWHTTPParser type] @ 0x100019bd4
int __cdecl -[DLWHTTPParser type](DLWHTTPParser *self, SEL a2)
{
  return llhttp_get_type(&self->hparser, a2);
}
