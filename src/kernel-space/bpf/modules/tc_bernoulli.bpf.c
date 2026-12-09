#include "bpf_maps.h"

#include "helpers.bpf.h"

char LICENSE[] SEC("license") = "GPL";

char CONFIG_KEYS[][CONFIG_KEY_SIZE] SEC(".config_keys") = {
    PACKET_LOSS_KEY,
    // Sentinel to mark the end of valid keys
    {0},
};

SEC("classifier")
int packet_handler(struct __sk_buff *skb)
{
	(void)skb;

	__u64 start_ns = bpf_ktime_get_ns();
	int dropped = bernoulli_should_drop();

	record_packet(dropped, start_ns);

	return dropped ? TC_ACT_SHOT : TC_ACT_OK;
}
