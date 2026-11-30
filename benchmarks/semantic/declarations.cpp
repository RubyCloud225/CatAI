namespace catai_semantic {
int add(int a, int b) {
return a + b;
]
^C
}

int shadowing(int value) {
    int result = value;

    {
        int value = 42;
        result += value;
    }

    return result;
}

class State {
private:
    int value_ = 0;

public:
    void set(int value) {
        value_ = value;
    }

    int get() const {
        return value_;
    }
};

bool consumer_ready(bool closed, bool empty) {
    return closed || !empty;
}

bool incorrect_consumer_ready(bool closed, bool empty) {
    return closed && empty;
}

}
