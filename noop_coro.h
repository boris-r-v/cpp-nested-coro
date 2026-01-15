#include <coroutine>
#include <iostream>

template<typename T>
struct return_block {
    T storage;

    constexpr void return_value(T value) noexcept {
        storage = value;
    }

    constexpr T result() noexcept {
        return storage;
    }
};

template<>
struct return_block<void> {
    constexpr void return_void() noexcept {};

    constexpr void result() noexcept {};
};

struct DoneGuard{

    DoneGuard( std::string_view cv ) : cv_(cv) {
        std::cout << "cls_core::Task::DoneGuard self<" << this << "> <"<< cv_ << "> C-TOR\n" ;
    }
    DoneGuard(DoneGuard const&) = delete;
    DoneGuard(DoneGuard&&) = delete;
    DoneGuard& operator=(DoneGuard const&) = delete;
    DoneGuard& operator=(DoneGuard&&) = delete;
    ~DoneGuard(){ 
        std::cout << "cls_core::Task::~DoneGuard self<" << this << "> <"<< cv_ << "> D-TOR\n" ;
    };
    private:
        std::string_view cv_;
};

template<class T, class IS = std::suspend_always>
struct Task
{
    struct coro_destroyer{
        coro_destroyer( std::coroutine_handle<> coro ): coroutine_(coro){}
        ~coro_destroyer( ){
            std::cout << "coro_destroyer DESTROY coroutine: " << coroutine_.address()  << '\n';
            coroutine_.destroy();
        }

        private:
            std::coroutine_handle<> coroutine_;
    };
    struct promise_type : public return_block<T>
    {
        auto get_return_object()
        {
            return Task(std::coroutine_handle<promise_type>::from_promise(*this));
        }
        IS initial_suspend() { return {}; }
        struct final_awaiter
        {
            
            bool await_ready() noexcept { return false; }
            void await_resume() noexcept {}
            auto await_suspend(std::coroutine_handle<promise_type> h) noexcept -> std::coroutine_handle<>
            {
                DoneGuard g( "Task::promise_type::final_awaiter::await_suspend");
                if ( h.promise().previous_coro_ )
                {
                    std::cout << "return given.coro_: " << h.address() << ", h.promise().previous_coro_: " << h.promise().previous_coro_.address() << '\n';
                    return h.promise().previous_coro_;
                }
                std::cout << "return std::noop_coroutine() coro: h: " << h.address() << '\n';
                coro_destroyer d(h);
                return std::noop_coroutine();
            }
        };
        final_awaiter final_suspend() noexcept { return {}; }
        void unhandled_exception() { throw; }
 
        std::coroutine_handle<> previous_coro_ = {};
    };
 
    explicit Task(std::coroutine_handle<promise_type> h) noexcept
        : self_coro_(h) 
    {
        std::string s ( std::is_same_v<T, void> ? "void" : "result" );
        std::cout << "Task<" << s << "> c-tor self:" << this << ", self_coro:" << self_coro_.address()  << '\n';
    }
    Task() = delete; //noexcept :self_coro_(nullptr) { }
    Task& operator=( Task const& ) = default;
    Task& operator=( Task&& ) = default;
    Task(Task const& other ) = default;
    Task(Task&& other )  = default;
    ~Task() = default;

    struct awaiter{
        bool await_ready() 
        { 
            return false; 
        }
        T await_resume() const noexcept 
        {
            coro_destroyer d(await_self_coro_);
            std::cout << "Task::awaiter::await_resume self_coro_: " << await_self_coro_.address() <<'\n' ;
            DoneGuard g("Task::awaiter::await_resume");
            if constexpr (std::is_same_v<T, void> )
            {
                return;
            } 
            else 
            {
                return await_self_coro_.promise().result();
            }        
        }         
        auto await_suspend(std::coroutine_handle<> h)
        {
            std::cout << "Task::awaiter::await_suspend promise().previous_coro_: " << h.address() << ", self_coro_: " << await_self_coro_.address() <<'\n' ;
            await_self_coro_.promise().previous_coro_ = h;
            return await_self_coro_;
        }
        std::coroutine_handle<promise_type> await_self_coro_;
    };
    awaiter operator co_await() { return awaiter{ self_coro_ }; }
      
    T operator()()
    { 
        DoneGuard g("Task::operator()()");
        self_coro_.resume();
        if constexpr (std::is_same_v<T, void> )
        {
            return;
        } 
        else 
        {
            return self_coro_.promise().result();
        }        
    }
 
    private:
        std::coroutine_handle<promise_type> self_coro_;
};
