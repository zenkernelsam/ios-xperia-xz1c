// -[DLWServer encryption] @ 0x100069144
id __cdecl -[DLWServer encryption](DLWServer *self, SEL a2)
{
  __CFString *v3; // x0

  if ( -[NSString hasPrefix:](self->_method, "hasPrefix:", CFSTR("mlkem768x25519plus")) )
    v3 = objc_retain(self->_method);
  else
    v3 = &stru_100735290;
  return objc_autoreleaseReturnValue(v3);
}
