// Copyright (c) 2015-2021 Lukin Aleksandr
// email: lukin.a.g.spb@gmail.com
using System;
using System.Collections.Generic;
using System.Net;
using System.Net.NetworkInformation;
using System.Net.Sockets;
using System.Text;

namespace MjpegProcessor
{
	/// <summary>
	/// Resolves hostnames of cameras on the local network and picks the local
	/// interface to connect through, so an active VPN that replaces the system
	/// DNS servers and routes local traffic into a tunnel does not break the stream.
	/// </summary>
	public static class CLocalDns
	{
		static readonly IPAddress MDnsGroup = IPAddress.Parse("224.0.0.251");
		const int MDnsPort = 5353;

		#region Resolve
		public static IPAddress Resolve(string host)
		{
			if(string.IsNullOrWhiteSpace(host)) return null;
			host = host.Trim().TrimEnd('.');

			IPAddress literal;
			if(IPAddress.TryParse(host, out literal))
				return literal;

			// The system resolver already answers local names correctly (a command line
			// ping proves it), so try it first to match what ping sees. If the VPN has
			// broken or replaced the system DNS, fall back to the local network.
			IPAddress result = ResolveWithSystem(host);
			if(result != null)
				return result;

			if(host.EndsWith(".local", StringComparison.OrdinalIgnoreCase))
			{
				// mDNS names are answered on the local link, not by a (possibly VPN) DNS server
				result = ResolveMDns(host);
			}
			else
			{
				// query the DNS servers of the local interfaces directly, bypassing
				// any DNS servers that the VPN may have installed into the system
				foreach(IPAddress server in GetLocalDnsServers())
				{
					result = QueryDns(server, host);
					if(result != null) break;
				}
			}

			return result;
		}
		#endregion Resolve

		#region GetLocalInterfaceForRemote
		public static IPAddress GetLocalInterfaceForRemote(IPAddress remote)
		{
			if(remote == null || remote.AddressFamily != AddressFamily.InterNetwork || IPAddress.IsLoopback(remote))
				return null;

			foreach(NetworkInterface ni in GetLocalInterfaces())
			{
				foreach(UnicastIPAddressInformation unicast in ni.GetIPProperties().UnicastAddresses)
				{
					IPAddress local = unicast.Address;
					if(local == null || local.AddressFamily != AddressFamily.InterNetwork || IPAddress.IsLoopback(local))
						continue;

					int prefix = (int)unicast.PrefixLength;
					if(prefix < 0 || prefix > 32)
						continue;

					if(IsSameSubnet(local, remote, prefix))
						return local;
				}
			}
			return null;
		}
		#endregion GetLocalInterfaceForRemote

		#region ResolveMDns
		static IPAddress ResolveMDns(string host)
		{
			byte[] query = BuildDnsQuery(host);
			foreach(NetworkInterface ni in GetLocalInterfaces())
			{
				IPAddress localIp = GetFirstIPv4(ni);
				if(localIp == null) continue;

				// standard mDNS port first, so multicast replies are received too
				try
				{
					using(UdpClient udp = new UdpClient())
					{
						udp.Client.SetSocketOption(SocketOptionLevel.Socket, SocketOptionName.ReuseAddress, true);
						udp.Client.ExclusiveAddressUse = false;
						udp.Client.Bind(new IPEndPoint(IPAddress.Any, MDnsPort));
						udp.Client.SetSocketOption(SocketOptionLevel.IP, SocketOptionName.AddMembership,
							new MulticastOption(MDnsGroup, localIp));
						udp.Client.ReceiveTimeout = 1500;
						IPAddress result = SendAndReceiveMDns(udp, query);
						if(result != null) return result;
					}
				}
				catch { }

				// fall back to an ephemeral port (unicast replies only)
				try
				{
					using(UdpClient udp = new UdpClient(new IPEndPoint(localIp, 0)))
					{
						udp.Client.ReceiveTimeout = 1500;
						IPAddress result = SendAndReceiveMDns(udp, query);
						if(result != null) return result;
					}
				}
				catch { }
			}
			return null;
		}

		static IPAddress SendAndReceiveMDns(UdpClient udp, byte[] query)
		{
			IPEndPoint multicast = new IPEndPoint(MDnsGroup, MDnsPort);
			udp.Send(query, query.Length, multicast);
			DateTime deadline = DateTime.UtcNow.AddMilliseconds(1500);
			while(DateTime.UtcNow < deadline)
			{
				try
				{
					IPEndPoint? remote = null;
						byte[] response = udp.Receive(ref remote);
						IPAddress result = ParseDnsARecord(response);
					if(result != null) return result;
				}
				catch(SocketException) { break; }
			}
			return null;
		}
		#endregion ResolveMDns

		#region QueryDns
		static IPAddress QueryDns(IPAddress server, string host)
		{
			try
			{
				byte[] query = BuildDnsQuery(host);
				using(UdpClient udp = new UdpClient())
				{
					udp.Client.ReceiveTimeout = 2000;
					udp.Connect(server, 53);
					udp.Send(query, query.Length);
					IPEndPoint? remote = null;
					byte[] response = udp.Receive(ref remote);
					return ParseDnsARecord(response);
				}
			}
			catch { return null; }
		}
		#endregion QueryDns

		#region ResolveWithSystem
		static IPAddress ResolveWithSystem(string host)
		{
			try
			{
				foreach(IPAddress address in Dns.GetHostAddresses(host))
				{
					if(address.AddressFamily == AddressFamily.InterNetwork && !IPAddress.IsLoopback(address))
						return address;
				}
			}
			catch { }
			return null;
		}
		#endregion ResolveWithSystem

		#region BuildDnsQuery
		static byte[] BuildDnsQuery(string host)
		{
			List<byte> data = new List<byte>();
			// header
			data.Add(0x12); data.Add(0x34);   // ID
			data.Add(0x01); data.Add(0x00);   // flags: RD
			data.Add(0x00); data.Add(0x01);   // QDCOUNT = 1
			data.Add(0x00); data.Add(0x00);   // ANCOUNT
			data.Add(0x00); data.Add(0x00);   // NSCOUNT
			data.Add(0x00); data.Add(0x00);   // ARCOUNT
			// question
			foreach(string label in host.Split('.'))
			{
				byte[] bytes = Encoding.ASCII.GetBytes(label);
				data.Add((byte)bytes.Length);
				data.AddRange(bytes);
			}
			data.Add(0x00);                   // root
			data.Add(0x00); data.Add(0x01);   // QTYPE = A
			data.Add(0x00); data.Add(0x01);   // QCLASS = IN
			return data.ToArray();
		}
		#endregion BuildDnsQuery

		#region ParseDnsARecord
		static IPAddress ParseDnsARecord(byte[] data)
		{
			if(data == null || data.Length < 12) return null;
			int qdcount = (data[4] << 8) | data[5];
			int ancount = (data[6] << 8) | data[7];
			int offset = 12;

			for(int q = 0; q < qdcount; q++)
			{
				offset = SkipName(data, offset);
				offset += 4;
			}

			for(int i = 0; i < ancount; i++)
			{
				if(offset + 10 > data.Length) return null;
				offset = SkipName(data, offset);
				int type = (data[offset] << 8) | data[offset + 1];
				int rdlength = (data[offset + 8] << 8) | data[offset + 9];
				int dataOffset = offset + 10;
				if(type == 1 && rdlength == 4 && dataOffset + 4 <= data.Length)
				{
					return new IPAddress(new byte[]
					{
						data[dataOffset], data[dataOffset + 1],
						data[dataOffset + 2], data[dataOffset + 3]
					});
				}
				offset = dataOffset + rdlength;
			}
			return null;
		}

		static int SkipName(byte[] data, int offset)
		{
			while(offset < data.Length)
			{
				byte len = data[offset];
				if((len & 0xC0) == 0xC0) return offset + 2;   // compression pointer
				if(len == 0) return offset + 1;
				offset += len + 1;
			}
			return offset;
		}
		#endregion ParseDnsARecord

		#region Helpers
		static List<NetworkInterface> GetLocalInterfaces()
		{
			List<NetworkInterface> result = new List<NetworkInterface>();
			try
			{
				foreach(NetworkInterface ni in NetworkInterface.GetAllNetworkInterfaces())
				{
					if(ni.OperationalStatus != OperationalStatus.Up)
						continue;
					if(ni.NetworkInterfaceType == NetworkInterfaceType.Loopback)
						continue;
					result.Add(ni);
				}
				// physical interfaces first, VPN / virtual interfaces last
				result.Sort((a, b) => (IsVpnInterface(a) ? 1 : 0).CompareTo(IsVpnInterface(b) ? 1 : 0));
			}
			catch { }
			return result;
		}

		static List<IPAddress> GetLocalDnsServers()
		{
			List<IPAddress> result = new List<IPAddress>();
			List<IPAddress> fallback = new List<IPAddress>();
			try
			{
				foreach(NetworkInterface ni in GetLocalInterfaces())
				{
					bool vpn = IsVpnInterface(ni);
					foreach(IPAddress dns in ni.GetIPProperties().DnsAddresses)
					{
						if(dns.AddressFamily != AddressFamily.InterNetwork)
							continue;
						if(vpn) fallback.Add(dns); else result.Add(dns);
					}
				}
			}
			catch { }
			return result.Count > 0 ? result : fallback;
		}

		static bool IsVpnInterface(NetworkInterface ni)
		{
			if(ni.NetworkInterfaceType == NetworkInterfaceType.Tunnel)
				return true;
			string description = (ni.Description ?? string.Empty) + " " + (ni.Name ?? string.Empty);
			foreach(string keyword in new[]
			{
				"tap", "tun", "wintun", "wireguard", "openvpn", "vpn",
				"tunneling", "virtual", "vmware", "hamachi", "zerotier"
			})
			{
				if(description.IndexOf(keyword, StringComparison.OrdinalIgnoreCase) >= 0)
					return true;
			}
			return false;
		}

		static IPAddress GetFirstIPv4(NetworkInterface ni)
		{
			foreach(UnicastIPAddressInformation unicast in ni.GetIPProperties().UnicastAddresses)
			{
				IPAddress address = unicast.Address;
				if(address != null && address.AddressFamily == AddressFamily.InterNetwork && !IPAddress.IsLoopback(address))
					return address;
			}
			return null;
		}

		static bool IsSameSubnet(IPAddress local, IPAddress remote, int prefixLength)
		{
			uint mask = prefixLength == 0 ? 0 : (0xFFFFFFFFu << (32 - prefixLength));
			return (ToUInt(local) & mask) == (ToUInt(remote) & mask);
		}

		static uint ToUInt(IPAddress address)
		{
			byte[] bytes = address.GetAddressBytes();
			return ((uint)bytes[0] << 24) | ((uint)bytes[1] << 16) | ((uint)bytes[2] << 8) | bytes[3];
		}
		#endregion Helpers
	}
}
