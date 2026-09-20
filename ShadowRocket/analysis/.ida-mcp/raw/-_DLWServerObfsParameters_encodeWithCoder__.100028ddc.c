// -[DLWServerObfsParameters encodeWithCoder:] @ 0x100028ddc
void __cdecl -[DLWServerObfsParameters encodeWithCoder:](DLWServerObfsParameters *self, SEL a2, id a3)
{
  NSString *host; // x20
  id v5; // x21

  host = self->_host;
  v5 = objc_retain(a3);
  objc_msgSend(v5, "encodeObject:forKey:", host, CFSTR("host"));
  objc_msgSend(v5, "encodeObject:forKey:", self->_obfs, CFSTR("obfs"));
  objc_msgSend(v5, "encodeObject:forKey:", self->_headers, CFSTR("headers"));
  objc_msgSend(v5, "encodeObject:forKey:", self->_options, CFSTR("options"));
  objc_release(v5);
}
