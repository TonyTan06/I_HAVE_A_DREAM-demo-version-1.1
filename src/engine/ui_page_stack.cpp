#include "engine/ui_page_stack.h"

#include <algorithm>
#include <utility>

UIPageStack::UIPageStack()
    : currentPage_(UIPage::None) {
}

bool UIPageStack::open(UIPage rootPage) {
    if (!isRootUIPage(rootPage)) return false;

    pages_.clear();
    pages_.push_back(rootPage);
    notifyCurrentPage();
    return true;
}

bool UIPageStack::push(UIPage page) {
    if (!isAllowedUIPagePush(current(), page)) return false;

    pages_.push_back(page);
    notifyCurrentPage();
    return true;
}

bool UIPageStack::back() {
    if (pages_.empty()) return false;

    pages_.pop_back();
    notifyCurrentPage();
    return true;
}

bool UIPageStack::cancel() {
    if (!canCancelUIPage(current())) return false;
    return back();
}

void UIPageStack::closeAll() {
    pages_.clear();
    notifyCurrentPage();
}

UIPage UIPageStack::current() const {
    return pages_.empty() ? UIPage::None : pages_.back();
}

UIPage UIPageStack::parent() const {
    return pages_.size() < 2 ? UIPage::None : pages_[pages_.size() - 2];
}

bool UIPageStack::contains(UIPage page) const {
    return std::find(pages_.begin(), pages_.end(), page) != pages_.end();
}

bool UIPageStack::isEmpty() const {
    return pages_.empty();
}

std::size_t UIPageStack::depth() const {
    return pages_.size();
}

const std::vector<UIPage>& UIPageStack::getPages() const {
    return pages_;
}

UIPageStack::ListenerId UIPageStack::addPageChangedListener(
    Listener listener) const {
    return currentPage_.addStateChangedListener(std::move(listener));
}

bool UIPageStack::removePageChangedListener(ListenerId listenerId) const {
    return currentPage_.removeStateChangedListener(listenerId);
}

void UIPageStack::notifyCurrentPage() {
    // 最上层页面没变（例如重新打开同一个根页面）时不发送事件。
    currentPage_.transitionTo(current());
}
