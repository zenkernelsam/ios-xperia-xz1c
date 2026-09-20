// -[DLWLogicalRule prepareGeoip] @ 0x100172a80
void __cdecl -[DLWLogicalRule prepareGeoip](DLWLogicalRule *self, SEL a2)
{
  id v3; // x20
  void *v4; // x21

  v3 = objc_retainAutoreleasedReturnValue(-[DLWLogicalRule parseResolved](self, "parseResolved"));
  v4 = objc_retainAutoreleasedReturnValue(objc_msgSend(v3, "uppercaseString"));
  -[DLWLogicalRule setArgument:](self, "setArgument:", v4);
  objc_release(v4);
  objc_release(v3);
}
