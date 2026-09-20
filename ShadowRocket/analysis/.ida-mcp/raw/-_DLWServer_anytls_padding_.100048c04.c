// -[DLWServer anytls_padding] @ 0x100048c04
id __cdecl -[DLWServer anytls_padding](DLWServer *self, SEL a2)
{
  DLWAnyTLSPadding *v3; // x20

  v3 = (DLWAnyTLSPadding *)objc_retainAutoreleasedReturnValue(objc_getAssociatedObject(self, &unk_100801470));
  if ( !v3 )
  {
    v3 = objc_alloc_init(&OBJC_CLASS___DLWAnyTLSPadding);
    objc_setAssociatedObject(self, &unk_100801470, v3, (void *)0x301);
  }
  return objc_autoreleaseReturnValue(v3);
}
