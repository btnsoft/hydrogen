#import <Foundation/Foundation.h>

#if TARGET_OS_IPHONE
#import <UIKit/UIImage.h>
#import <UIKit/UIApplication.h>
#else
#import <AppKit/AppKit.h>
#endif


#include "ios.h"
#include "Image.h"

#import <mach/mach.h>

namespace oxygine
{
	namespace file
	{
		std::string getSupportFolder()
		{
            NSString* bundleID = [[NSBundle mainBundle] bundleIdentifier];
            if (!bundleID) // plain executable, not an .app bundle
                bundleID = [[NSProcessInfo processInfo] processName];
            NSFileManager*fm = [NSFileManager defaultManager];
            NSURL*    dirPath = nil;
            
            // Find the application support directory in the home directory.
            NSArray* appSupportDir = [fm URLsForDirectory:NSApplicationSupportDirectory
                                                inDomains:NSUserDomainMask];
            if ([appSupportDir count] > 0)
            {
                // Append the bundle ID to the URL for the
                // Application Support directory
                dirPath = [[appSupportDir objectAtIndex:0] URLByAppendingPathComponent:bundleID];
                
                // If the directory does not exist, this method creates it.
                // This method is only available in OS X v10.7 and iOS 5.0 or later.
                NSError*    theError = nil;
                if (![fm createDirectoryAtURL:dirPath withIntermediateDirectories:YES
                                   attributes:nil error:&theError])
                {
                    // Handle the error.
                    
                    return nil;
                }
            }
            
            return dirPath.fileSystemRepresentation;
        }
	}
    
    namespace operations
    {
        void blit(const ImageData &src, const ImageData &dest);
        void blitPremultiply(const ImageData &src, const ImageData &dest);
    }
    
    
    void iosGetMemoryUsage(size_t &a)
    {
        struct task_basic_info info;
        mach_msg_type_number_t size = sizeof(info);
        kern_return_t kerr = task_info(mach_task_self(),
                                       TASK_BASIC_INFO,
                                       (task_info_t)&info,
                                       &size);
        if( kerr == KERN_SUCCESS ) {
            a = info.resident_size;
        } else {
            a = 0;
        }
    }
    
    void iosNavigate(const char *url_)
    {
#if TARGET_OS_IPHONE
        NSURL *url = [NSURL URLWithString: [NSString stringWithUTF8String:url_]];
        [[UIApplication sharedApplication] openURL:url];
#endif
    }
    
    
    int64 iosGetFreeDiskspace()
    {
        int64 totalSpace = 0;
        int64 totalFreeSpace = 0;
        NSError *error = nil;
        NSArray *paths = NSSearchPathForDirectoriesInDomains(NSDocumentDirectory, NSUserDomainMask, YES);
        NSDictionary *dictionary = [[NSFileManager defaultManager] attributesOfFileSystemForPath:[paths lastObject] error: &error];
        
        if (dictionary) {
            NSNumber *fileSystemSizeInBytes = [dictionary objectForKey: NSFileSystemSize];
            NSNumber *freeFileSystemSizeInBytes = [dictionary objectForKey:NSFileSystemFreeSize];
            totalSpace = [fileSystemSizeInBytes unsignedLongLongValue];
            totalFreeSpace = [freeFileSystemSizeInBytes unsignedLongLongValue];
            NSLog(@"Memory Capacity of %llu MiB with %llu MiB Free memory available.", ((totalSpace/1024ll)/1024ll), ((totalFreeSpace/1024ll)/1024ll));
        } else {
            NSLog(@"Error Obtaining System Memory Info: Domain = %@, Code = %ld", [error domain], (long)[error code]);
        }  
        
        return totalFreeSpace;
    }
}
