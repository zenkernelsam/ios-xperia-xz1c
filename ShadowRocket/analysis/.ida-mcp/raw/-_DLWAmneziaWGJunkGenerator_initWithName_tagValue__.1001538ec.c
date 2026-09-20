// -[DLWAmneziaWGJunkGenerator initWithName:tagValue:] @ 0x1001538ec
DLWAmneziaWGJunkGenerator *__cdecl -[DLWAmneziaWGJunkGenerator initWithName:tagValue:](
        DLWAmneziaWGJunkGenerator *self,
        SEL a2,
        id a3,
        id a4)
{
  id v6; // x19
  id v7; // x20
  DLWAmneziaWGJunkGenerator *v8; // x21
  NSString *v9; // x0
  NSString *name; // x8
  NSString *v11; // x0
  NSString *tagValue; // x8
  NSMutableArray *v13; // x0
  NSMutableArray *generators; // x8
  objc_super v16; // [xsp+0h] [xbp-30h] BYREF

  v6 = objc_retain(a3);
  v7 = objc_retain(a4);
  v16.receiver = self;
  v16.super_class = (Class)&OBJC_CLASS___DLWAmneziaWGJunkGenerator;
  v8 = -[DLWAmneziaWGJunkGenerator init](&v16, "init");
  if ( v8 )
  {
    v9 = (NSString *)objc_msgSend(v6, "copy");
    name = v8->_name;
    v8->_name = v9;
    objc_release(name);
    v11 = (NSString *)objc_msgSend(v7, "copy");
    tagValue = v8->_tagValue;
    v8->_tagValue = v11;
    objc_release(tagValue);
    v13 = objc_retainAutoreleasedReturnValue(+[NSMutableArray array](&OBJC_CLASS___NSMutableArray, "array"));
    generators = v8->_generators;
    v8->_generators = v13;
    objc_release(generators);
    v8->_packetSize = 0;
  }
  objc_release(v7);
  objc_release(v6);
  return v8;
}
