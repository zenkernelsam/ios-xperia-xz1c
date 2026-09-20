// -[DLWConfigReader mitmItem] @ 0x100169ac8
id __cdecl -[DLWConfigReader mitmItem](DLWConfigReader *self, SEL a2)
{
  DLWMitmItem *v3; // x20
  id v4; // x19
  DLWMitmItem *v5; // x20

  v3 = objc_alloc(&OBJC_CLASS___DLWMitmItem);
  v4 = objc_retainAutoreleasedReturnValue(-[DLWConfigReader rootCert](self, "rootCert"));
  v5 = -[DLWMitmItem initWithConfig:](v3, "initWithConfig:", v4);
  objc_release(v4);
  return objc_autoreleaseReturnValue(v5);
}
