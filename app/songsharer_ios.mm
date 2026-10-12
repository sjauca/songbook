#include <QString>

#import <UIKit/UIKit.h>

// Presents the iOS share sheet for a file. Kept in its own Objective-C++ file so the rest
// of SongSharer stays plain C++.
bool shareFileIos(const QString &path)
{
    UIViewController *presenter = nil;
    for (UIScene *scene in UIApplication.sharedApplication.connectedScenes) {
        if (![scene isKindOfClass:UIWindowScene.class])
            continue;
        for (UIWindow *window in static_cast<UIWindowScene *>(scene).windows) {
            if (window.isKeyWindow)
                presenter = window.rootViewController;
        }
    }
    // Present on top of whatever is already showing, or iOS refuses
    while (presenter.presentedViewController)
        presenter = presenter.presentedViewController;
    if (!presenter)
        return false;

    NSURL *url = [NSURL fileURLWithPath:path.toNSString()];
    UIActivityViewController *sheet = [[UIActivityViewController alloc] initWithActivityItems:@[url]
                                                                        applicationActivities:nil];
    // On iPad the sheet is a popover and needs an anchor; the Share button is at the bottom right
    if (sheet.popoverPresentationController) {
        UIView *view = presenter.view;
        sheet.popoverPresentationController.sourceView = view;
        sheet.popoverPresentationController.sourceRect =
            CGRectMake(view.bounds.size.width - 40, view.bounds.size.height - 40, 1, 1);
    }
    [presenter presentViewController:sheet animated:YES completion:nil];
    return true;
}
