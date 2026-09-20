// -[DLWServerFragment dictionary] @ 0x10005e654
id __cdecl -[DLWServerFragment dictionary](DLWServerFragment *self, SEL a2)
{
  NSNumber *v3; // x19
  NSNumber *v4; // x20
  NSNumber *v5; // x21
  NSNumber *v6; // x23
  NSNumber *v7; // x24
  NSNumber *v8; // x25
  NSNumber *v9; // x0
  NSNumber *v10; // x26
  const __CFString *packets; // x8
  NSDictionary *v12; // x22
  _QWORD v14[8]; // [xsp+8h] [xbp-C8h] BYREF
  _QWORD v15[8]; // [xsp+48h] [xbp-88h] BYREF

  v14[0] = CFSTR("Enabled");
  v3 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithBool:](&OBJC_CLASS___NSNumber, "numberWithBool:", self->_enabled));
  v15[0] = v3;
  v14[1] = CFSTR("LengthMin");
  v4 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithUnsignedShort:](&OBJC_CLASS___NSNumber, "numberWithUnsignedShort:", self->_lengthMin));
  v15[1] = v4;
  v14[2] = CFSTR("LengthMax");
  v5 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithUnsignedShort:](&OBJC_CLASS___NSNumber, "numberWithUnsignedShort:", self->_lengthMax));
  v15[2] = v5;
  v14[3] = CFSTR("IntervalMin");
  v6 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithUnsignedShort:](&OBJC_CLASS___NSNumber, "numberWithUnsignedShort:", self->_intervalMin));
  v15[3] = v6;
  v14[4] = CFSTR("IntervalMax");
  v7 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithUnsignedShort:](&OBJC_CLASS___NSNumber, "numberWithUnsignedShort:", self->_intervalMax));
  v15[4] = v7;
  v14[5] = CFSTR("PacketsStart");
  v8 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithUnsignedShort:](&OBJC_CLASS___NSNumber, "numberWithUnsignedShort:", self->_packetsStart));
  v15[5] = v8;
  v14[6] = CFSTR("PacketsEnd");
  v9 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithUnsignedShort:](&OBJC_CLASS___NSNumber, "numberWithUnsignedShort:", self->_packetsEnd));
  v10 = v9;
  v14[7] = CFSTR("Packets");
  packets = (const __CFString *)self->_packets;
  if ( !packets )
    packets = CFSTR("tlshello");
  v15[6] = v9;
  v15[7] = packets;
  v12 = objc_retainAutoreleasedReturnValue(
          +[NSDictionary dictionaryWithObjects:forKeys:count:](
            &OBJC_CLASS___NSDictionary,
            "dictionaryWithObjects:forKeys:count:",
            v15,
            v14,
            8));
  objc_release(v10);
  objc_release(v8);
  objc_release(v7);
  objc_release(v6);
  objc_release(v5);
  objc_release(v4);
  objc_release(v3);
  return objc_autoreleaseReturnValue(v12);
}
