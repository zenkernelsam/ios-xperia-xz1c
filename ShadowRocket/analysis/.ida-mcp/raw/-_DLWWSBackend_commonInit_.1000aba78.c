// -[DLWWSBackend commonInit] @ 0x1000aba78 size=0x6c
void __cdecl -[DLWWSBackend commonInit](DLWWSBackend *self, SEL a2)
{
  llhttp__internal_s *p_http; // x20

  *(_QWORD *)self->ws.mask = 0;
  *((_QWORD *)&self->ws + 2) = 0;
  self->ws.bytes_remaining = 0;
  *(_WORD *)((char *)&self->ws + 15) &= 0xC0FEu;
  p_http = &self->http;
  llhttp_init(&self->http, 2, &unk_10071A6D0);
  p_http->data = self;
  -[DLWWSBackend setAsPlugin:](self, "setAsPlugin:", 1);
}