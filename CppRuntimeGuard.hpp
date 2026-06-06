/**
 * @file CppRuntimeGuard.hpp
 * @brief C++ 运行时约束。
 */
#pragma once

/**
 * @brief 禁止在项目中使用动态分配。
 */
#define new COMPILE_TIME_ERROR__DO_NOT_USE_NEW

/**
 * @brief 禁止在项目中使用动态释放。
 */
#define delete COMPILE_TIME_ERROR__DO_NOT_USE_DELETE
