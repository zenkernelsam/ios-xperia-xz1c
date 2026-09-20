// -[DLWServerObfsParameters copyWithZone:] @ 0x100028e60
id __cdecl -[DLWServerObfsParameters copyWithZone:](DLWServerObfsParameters *self, SEL a2, _NSZone *a3)
{
  void *v4; // x19

  v4 = objc_msgSend(objc_msgSend((id)objc_opt_class(self), "allocWithZone:", a3), "init");
  objc_msgSend(v4, "setHost:", self->_host);
  objc_msgSend(v4, "setObfs:", self->_obfs);
  objc_msgSend(v4, "setHeaders:", self->_headers);
  objc_msgSend(v4, "setOptions:", self->_options);
  return v4;
}
