// Copyright 2026 Citra Emulator Project / Azahar Emulator Project
// Licensed under GPLv2 or any later version
// Refer to the misc/licenses/gplv2.txt file included.

#import <CoreImage/CoreImage.h>
#include <QImage>
#include <QString>
#include "citra_qt/two_screens/qr_code.h"

QImage CreateQrCode(const QString& text) {
    @autoreleasepool {
        const QByteArray utf8 = text.toUtf8();
        CIFilter* filter = [CIFilter filterWithName:@"CIQRCodeGenerator"];
        [filter setValue:[NSData dataWithBytes:utf8.constData() length:utf8.size()]
                  forKey:@"inputMessage"];
        [filter setValue:@"M" forKey:@"inputCorrectionLevel"];
        CIImage* output = filter.outputImage;
        if (!output) {
            return {};
        }
        const CGRect extent = output.extent;
        QImage image(extent.size.width, extent.size.height, QImage::Format_RGBA8888);
        CGColorSpaceRef space = CGColorSpaceCreateDeviceRGB();
        [[CIContext context] render:output
                           toBitmap:image.bits()
                           rowBytes:image.bytesPerLine()
                             bounds:extent
                             format:kCIFormatRGBA8
                         colorSpace:space];
        CGColorSpaceRelease(space);
        return image;
    }
}
