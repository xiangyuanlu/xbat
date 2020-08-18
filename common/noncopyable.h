#pragma once

namespace  xbrother
{
namespace util
{
struct noncopyable
{
    noncopyable(){};
    noncopyable(const noncopyable &) = delete;
    noncopyable &operator=(const noncopyable &) = delete;
};
} // namespace util
} // namespace xborad