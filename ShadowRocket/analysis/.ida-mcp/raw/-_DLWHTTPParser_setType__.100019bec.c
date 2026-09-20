// -[DLWHTTPParser setType:] @ 0x100019bec
void __cdecl -[DLWHTTPParser setType:](DLWHTTPParser *self, SEL a2, int a3)
{
  self->hparser.type = a3;
  llhttp_reset(&self->hparser);
  llhttp_set_lenient_version(&self->hparser, 1);
  llhttp_set_lenient_optional_lf_after_cr(&self->hparser, 1);
  llhttp_set_lenient_optional_cr_before_lf(&self->hparser, 1);
}
