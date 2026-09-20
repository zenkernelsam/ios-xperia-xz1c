// -[DLWXHTTP2Socket parentSocket] @ 0x1000c13f0
DLWXHTTP2Socket *__cdecl -[DLWXHTTP2Socket parentSocket](DLWXHTTP2Socket *self, SEL a2)
{
  return (DLWXHTTP2Socket *)objc_autoreleaseReturnValue(objc_loadWeakRetained((id *)&self->_parentSocket));
}
