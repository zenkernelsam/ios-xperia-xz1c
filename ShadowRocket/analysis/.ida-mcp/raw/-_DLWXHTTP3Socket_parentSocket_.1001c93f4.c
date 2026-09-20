// -[DLWXHTTP3Socket parentSocket] @ 0x1001c93f4
DLWXHTTP3Socket *__cdecl -[DLWXHTTP3Socket parentSocket](DLWXHTTP3Socket *self, SEL a2)
{
  return (DLWXHTTP3Socket *)objc_autoreleaseReturnValue(objc_loadWeakRetained((id *)&self->_parentSocket));
}
